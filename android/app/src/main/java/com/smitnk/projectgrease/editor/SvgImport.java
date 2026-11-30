package com.smitnk.projectgrease.editor;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * SVG import for Project Grease (behaviour of Blender's io "Import SVG" for Grease Pencil, which
 * turns every SVG shape into a stroke, flattening curves).
 * Supported: path (M L H V C S Q T A Z, relative and absolute; arcs exact), polyline, polygon, line, rect,
 * circle, ellipse; stroke / fill colors (#rgb, #rrggbb, rgb()), stroke-width. Not supported:
 * gradients, CSS stylesheets. Transforms (element and nested <g>) and elliptical arcs are supported.
 */
public final class SvgImport {
    public static final class Stroke {
        public final List<float[]> points = new ArrayList<>();
        public boolean closed;
        public int strokeArgb = 0xFF000000;
        public Integer fillArgb; // null = no fill
        public float width = 1f;
    }

    public static final int CURVE_SEGMENTS = 12;
    public static final int CIRCLE_SEGMENTS = 32;

    private static final Pattern ELEMENT = Pattern.compile("<(path|polyline|polygon|line|rect|circle|ellipse)\\b([^>]*)>", Pattern.CASE_INSENSITIVE);
    private static final Pattern GROUP = Pattern.compile("<g\\b([^>]*)>|</g\\s*>", Pattern.CASE_INSENSITIVE);
    private static final Pattern ATTR = Pattern.compile("([a-zA-Z_:][-a-zA-Z0-9_:.]*)\\s*=\\s*(?:\"([^\"]*)\"|'([^']*)')");
    /** Comments, CDATA, the DOCTYPE and the non-rendered containers (their shapes are definitions, not drawing). */
    private static final Pattern SKIPPED = Pattern.compile(
        "<!--.*?-->|<!\\[CDATA\\[.*?\\]\\]>|<!DOCTYPE[^\\[>]*(?:\\[.*?\\])?[^>]*>|<(defs|clipPath|mask|symbol|metadata|pattern|marker)\\b[^>]*?(?:/>|>.*?</\\1\\s*>)",
        Pattern.CASE_INSENSITIVE | Pattern.DOTALL);
    private static final Pattern NUMBER = Pattern.compile("[-+]?(?:\\d+\\.?\\d*|\\.\\d+)(?:[eE][-+]?\\d+)?");

    private SvgImport() {}

    public static List<Stroke> parse(String svg) {
        List<Stroke> out = new ArrayList<>();
        svg = SKIPPED.matcher(svg).replaceAll("");
        Matcher m0 = ELEMENT.matcher(svg);
        // one pass over the <g> / </g> tags, in step with the elements: the open groups' transforms form a stack
        Matcher groups = GROUP.matcher(svg);
        boolean haveGroup = groups.find();
        java.util.ArrayDeque<double[]> stack = new java.util.ArrayDeque<>();
        while (m0.find()) {
            while (haveGroup && groups.end() <= m0.start()) {
                if (groups.group().startsWith("</")) { if (!stack.isEmpty()) stack.pop(); }
                else if (!groups.group(1).trim().endsWith("/")) stack.push(transform(attrs(groups.group(1)).get("transform"))); // <g/> opens nothing
                haveGroup = groups.find();
            }
            String tag = m0.group(1).toLowerCase(Locale.ROOT);
            java.util.Map<String, String> a = attrs(m0.group(2));
            List<Stroke> made = new ArrayList<>();
            switch (tag) {
                case "path": made.addAll(path(a.getOrDefault("d", ""))); break;
                case "polyline": case "polygon": {
                    Stroke s = new Stroke();
                    float[] n = numbers(a.getOrDefault("points", ""));
                    for (int i = 0; i + 1 < n.length; i += 2) s.points.add(new float[]{n[i], n[i + 1]});
                    s.closed = tag.equals("polygon");
                    made.add(s);
                    break;
                }
                case "line": {
                    Stroke s = new Stroke();
                    s.points.add(new float[]{f(a, "x1"), f(a, "y1")});
                    s.points.add(new float[]{f(a, "x2"), f(a, "y2")});
                    made.add(s);
                    break;
                }
                case "rect": {
                    float x = f(a, "x"), y = f(a, "y"), w = f(a, "width"), h = f(a, "height");
                    Stroke s = new Stroke();
                    s.points.add(new float[]{x, y}); s.points.add(new float[]{x + w, y});
                    s.points.add(new float[]{x + w, y + h}); s.points.add(new float[]{x, y + h});
                    s.closed = true;
                    made.add(s);
                    break;
                }
                case "circle": case "ellipse": {
                    float cx = f(a, "cx"), cy = f(a, "cy");
                    float rx = tag.equals("circle") ? f(a, "r") : f(a, "rx");
                    float ry = tag.equals("circle") ? rx : f(a, "ry");
                    Stroke s = new Stroke();
                    for (int i = 0; i < CIRCLE_SEGMENTS; i++) {
                        double t = 2 * Math.PI * i / CIRCLE_SEGMENTS;
                        s.points.add(new float[]{cx + rx * (float) Math.cos(t), cy + ry * (float) Math.sin(t)});
                    }
                    s.closed = true;
                    made.add(s);
                    break;
                }
                default: break;
            }
            double[] m = mul(composed(stack), transform(a.get("transform")));
            for (Stroke st : made) for (float[] q : st.points) {
                float qx = q[0], qy = q[1];
                q[0] = (float) (m[0] * qx + m[2] * qy + m[4]);
                q[1] = (float) (m[1] * qx + m[3] * qy + m[5]);
            }
            String style = a.getOrDefault("style", "");
            String stroke = styleOr(style, "stroke", a.get("stroke"));
            String fill = styleOr(style, "fill", a.get("fill"));
            String width = styleOr(style, "stroke-width", a.get("stroke-width"));
            for (Stroke s : made) {
                if (s.points.size() < 2) continue;
                Integer sc = color(stroke);
                if (sc != null) s.strokeArgb = sc;
                // SVG's default fill is black for closed shapes; only an explicit fill becomes a GP fill
                s.fillArgb = fill == null ? null : color(fill);
                if (width != null) {
                    float[] w = numbers(width);
                    if (w.length > 0 && w[0] > 0) s.width = w[0];
                }
                out.add(s);
            }
        }
        return out;
    }

    /** Composed transform of the open groups on [stack] (outermost first when composing). */
    private static double[] composed(java.util.ArrayDeque<double[]> stack) {
        double[] m = {1, 0, 0, 1, 0, 0};
        java.util.Iterator<double[]> it = stack.descendingIterator();
        while (it.hasNext()) m = mul(m, it.next());
        return m;
    }

    private static java.util.Map<String, String> attrs(String text) {
        java.util.Map<String, String> map = new java.util.HashMap<>();
        Matcher m = ATTR.matcher(text);
        while (m.find()) map.put(m.group(1).toLowerCase(Locale.ROOT), m.group(2) != null ? m.group(2) : m.group(3));
        return map;
    }

    private static float f(java.util.Map<String, String> a, String key) {
        float[] n = numbers(a.getOrDefault(key, "0"));
        return n.length > 0 ? n[0] : 0f;
    }

    static float[] numbers(String text) {
        Matcher m = NUMBER.matcher(text);
        List<Float> list = new ArrayList<>();
        while (m.find()) {
            float v = Float.parseFloat(m.group());
            list.add(Float.isFinite(v) ? v : 0f); // 1e999 parses to Infinity: a stroke point at infinity would poison the bounds
        }
        float[] r = new float[list.size()];
        for (int i = 0; i < r.length; i++) r[i] = list.get(i);
        return r;
    }

    private static String styleOr(String style, String key, String fallback) {
        for (String part : style.split(";")) {
            int c = part.indexOf(':');
            if (c > 0 && part.substring(0, c).trim().equalsIgnoreCase(key)) return part.substring(c + 1).trim();
        }
        return fallback;
    }

    /** #rgb, #rrggbb, rgb(r,g,b); "none" or unknown -> null. */
    static Integer color(String text) {
        if (text == null) return null;
        String t = text.trim().toLowerCase(Locale.ROOT);
        if (t.startsWith("#")) {
            String h = t.substring(1);
            if (h.length() == 3) h = "" + h.charAt(0) + h.charAt(0) + h.charAt(1) + h.charAt(1) + h.charAt(2) + h.charAt(2);
            if (h.length() != 6) return null;
            try { return 0xFF000000 | Integer.parseInt(h, 16); } catch (NumberFormatException e) { return null; }
        }
        if (t.startsWith("rgb(")) {
            float[] n = numbers(t);
            if (n.length < 3) return null;
            return 0xFF000000 | (clamp255(n[0]) << 16) | (clamp255(n[1]) << 8) | clamp255(n[2]);
        }
        switch (t) {
            case "black": return 0xFF000000;
            case "white": return 0xFFFFFFFF;
            case "red": return 0xFFFF0000;
            case "green": return 0xFF008000;
            case "blue": return 0xFF0000FF;
            default: return null;
        }
    }

    private static int clamp255(float v) { return Math.max(0, Math.min(255, Math.round(v))); }

    /** Path data to strokes; every M starts a new stroke, Z closes the current one. */
    static List<Stroke> path(String d) {
        List<Stroke> out = new ArrayList<>();
        Stroke cur = null;
        float x = 0, y = 0, sx = 0, sy = 0, lcx = 0, lcy = 0;
        char cmd = 0, prev = 0;
        // a scanner, not a token list: arc flags are single characters ("a1 1 0 011 1" has the flags 0 and 1, then x = 1)
        Matcher num = NUMBER.matcher(d);
        int len = d.length();
        int[] at = {0};
        while (true) {
            skipSeparators(d, at);
            if (at[0] >= len) break;
            char ch = d.charAt(at[0]);
            if (Character.isLetter(ch)) { cmd = ch; at[0]++; if (cmd == 'Z' || cmd == 'z') {
                if (cur != null) cur.closed = true;
                x = sx; y = sy; cur = null; prev = cmd; continue; } continue; }
            if (cmd == 0) break; // numbers before any command
            boolean rel = Character.isLowerCase(cmd);
            char c = Character.toUpperCase(cmd);
            int need = c == 'H' || c == 'V' ? 1 : c == 'C' ? 6 : c == 'S' || c == 'Q' ? 4 : c == 'A' ? 7 : 2;
            float[] v = new float[need];
            boolean ok = true;
            for (int k = 0; k < need && ok; k++) {
                skipSeparators(d, at);
                if (c == 'A' && (k == 3 || k == 4)) {
                    char fl = at[0] < len ? d.charAt(at[0]) : 0;
                    if (fl == '0' || fl == '1') { v[k] = fl - '0'; at[0]++; } else ok = false;
                } else {
                    num.region(at[0], len);
                    if (num.lookingAt()) {
                        v[k] = Float.parseFloat(num.group());
                        at[0] = num.end();
                        if (!Float.isFinite(v[k])) ok = false;
                    } else ok = false;
                }
            }
            if (!ok) break; // incomplete or malformed argument list (a letter where a number belongs, "M10 Z"): keep what was read
            float ox = rel ? x : 0, oy = rel ? y : 0;
            if (c != 'M' && cur == null) { // drawing after Z (or without M) starts at the current point
                cur = new Stroke(); out.add(cur); cur.points.add(new float[]{x, y});
            }
            switch (c) {
                case 'M':
                    cur = new Stroke(); out.add(cur);
                    x = ox + v[0]; y = oy + v[1]; sx = x; sy = y;
                    cur.points.add(new float[]{x, y});
                    cmd = rel ? 'l' : 'L'; // following pairs are line-tos
                    break;
                case 'L': x = ox + v[0]; y = oy + v[1]; pt(cur, x, y); break;
                case 'H': x = (rel ? x : 0) + v[0]; pt(cur, x, y); break;
                case 'V': y = (rel ? y : 0) + v[0]; pt(cur, x, y); break;
                case 'A': {
                    float ex = ox + v[5], ey = oy + v[6];
                    arc(cur, x, y, Math.abs(v[0]), Math.abs(v[1]), v[2], v[3] != 0, v[4] != 0, ex, ey);
                    x = ex; y = ey;
                    break;
                }
                case 'C': case 'S': {
                    float c1x, c1y;
                    if (c == 'C') { c1x = ox + v[0]; c1y = oy + v[1]; }
                    else {
                        boolean smooth = "CcSs".indexOf(prev) >= 0;
                        c1x = smooth ? 2 * x - lcx : x; c1y = smooth ? 2 * y - lcy : y;
                    }
                    int o = c == 'C' ? 2 : 0;
                    float c2x = ox + v[o], c2y = oy + v[o + 1], ex = ox + v[o + 2], ey = oy + v[o + 3];
                    for (int s = 1; s <= CURVE_SEGMENTS; s++) {
                        float tt = (float) s / CURVE_SEGMENTS, u = 1 - tt;
                        pt(cur, u*u*u*x + 3*u*u*tt*c1x + 3*u*tt*tt*c2x + tt*tt*tt*ex,
                                      u*u*u*y + 3*u*u*tt*c1y + 3*u*tt*tt*c2y + tt*tt*tt*ey);
                    }
                    lcx = c2x; lcy = c2y; x = ex; y = ey;
                    break;
                }
                case 'Q': case 'T': {
                    float qx, qy;
                    if (c == 'Q') { qx = ox + v[0]; qy = oy + v[1]; }
                    else {
                        boolean smooth = "QqTt".indexOf(prev) >= 0;
                        qx = smooth ? 2 * x - lcx : x; qy = smooth ? 2 * y - lcy : y;
                    }
                    int o = c == 'Q' ? 2 : 0;
                    float ex = ox + v[o], ey = oy + v[o + 1];
                    for (int s = 1; s <= CURVE_SEGMENTS; s++) {
                        float tt = (float) s / CURVE_SEGMENTS, u = 1 - tt;
                        pt(cur, u*u*x + 2*u*tt*qx + tt*tt*ex, u*u*y + 2*u*tt*qy + tt*tt*ey);
                    }
                    lcx = qx; lcy = qy; x = ex; y = ey;
                    break;
                }
                default: break;
            }
            prev = cmd;
        }
        return out;
    }

    private static void skipSeparators(String d, int[] at) {
        while (at[0] < d.length()) {
            char c = d.charAt(at[0]);
            if (c == ',' || Character.isWhitespace(c)) at[0]++; else break;
        }
    }

    /** SVG 1.1 implementation notes F.6.5: endpoint to centre parameterization, then sampled. */
    static void arc(Stroke cur, float x1, float y1, float rx, float ry, float phiDeg, boolean large, boolean sweep, float x2, float y2) {
        if (rx == 0 || ry == 0 || (x1 == x2 && y1 == y2)) { pt(cur, x2, y2); return; }
        double phi = Math.toRadians(phiDeg), c = Math.cos(phi), s = Math.sin(phi);
        double dx = (x1 - x2) / 2.0, dy = (y1 - y2) / 2.0;
        double x1p = c * dx + s * dy, y1p = -s * dx + c * dy;
        double lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
        if (lam > 1) { double k = Math.sqrt(lam); rx *= k; ry *= k; }
        double num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
        double den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
        double co = Math.sqrt(Math.max(0, num / den)) * (large == sweep ? -1 : 1);
        double cxp = co * rx * y1p / ry, cyp = -co * ry * x1p / rx;
        double cx = c * cxp - s * cyp + (x1 + x2) / 2.0, cy = s * cxp + c * cyp + (y1 + y2) / 2.0;
        double t1 = Math.atan2((y1p - cyp) / ry, (x1p - cxp) / rx);
        double t2 = Math.atan2((-y1p - cyp) / ry, (-x1p - cxp) / rx);
        double dt = t2 - t1;
        if (sweep && dt < 0) dt += 2 * Math.PI;
        if (!sweep && dt > 0) dt -= 2 * Math.PI;
        int n = Math.max(2, (int) Math.ceil(Math.abs(dt) / (2 * Math.PI) * CIRCLE_SEGMENTS));
        for (int i = 1; i <= n; i++) {
            double t = t1 + dt * i / n;
            double ex = rx * Math.cos(t), ey = ry * Math.sin(t);
            if (i == n) { pt(cur, x2, y2); break; }
            pt(cur, (float) (c * ex - s * ey + cx), (float) (s * ex + c * ey + cy));
        }
    }

    /** transform="..." (matrix, translate, scale, rotate, skewX, skewY), applied right to left. */
    static double[] transform(String text) {
        double[] m = {1, 0, 0, 1, 0, 0};
        if (text == null) return m;
        Matcher t = Pattern.compile("(matrix|translate|scale|rotate|skewX|skewY)\\s*\\(([^)]*)\\)").matcher(text);
        while (t.find()) {
            float[] a = numbers(t.group(2));
            double[] k;
            switch (t.group(1)) {
                case "matrix": k = a.length >= 6 ? new double[]{a[0], a[1], a[2], a[3], a[4], a[5]} : new double[]{1, 0, 0, 1, 0, 0}; break;
                case "translate": k = new double[]{1, 0, 0, 1, a.length > 0 ? a[0] : 0, a.length > 1 ? a[1] : 0}; break;
                case "scale": { double sx = a.length > 0 ? a[0] : 1, sy = a.length > 1 ? a[1] : sx; k = new double[]{sx, 0, 0, sy, 0, 0}; break; }
                case "rotate": {
                    double r = Math.toRadians(a.length > 0 ? a[0] : 0), c = Math.cos(r), s = Math.sin(r);
                    k = new double[]{c, s, -s, c, 0, 0};
                    if (a.length >= 3) k = mul(mul(new double[]{1, 0, 0, 1, a[1], a[2]}, k), new double[]{1, 0, 0, 1, -a[1], -a[2]});
                    break;
                }
                case "skewX": k = new double[]{1, 0, Math.tan(Math.toRadians(a.length > 0 ? a[0] : 0)), 1, 0, 0}; break;
                default: k = new double[]{1, Math.tan(Math.toRadians(a.length > 0 ? a[0] : 0)), 0, 1, 0, 0}; break;
            }
            m = mul(m, k);
        }
        return m;
    }

    static double[] mul(double[] a, double[] b) {
        return new double[]{a[0] * b[0] + a[2] * b[1], a[1] * b[0] + a[3] * b[1], a[0] * b[2] + a[2] * b[3],
                            a[1] * b[2] + a[3] * b[3], a[0] * b[4] + a[2] * b[5] + a[4], a[1] * b[4] + a[3] * b[5] + a[5]};
    }

    private static void pt(Stroke cur, float x, float y) {
        cur.points.add(new float[]{x, y});
    }
}
