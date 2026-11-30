# Release currently builds with isMinifyEnabled = false, so these rules are inactive.
# They are kept so turning R8 on later cannot rename/strip JNI entry points
# (UnsatisfiedLinkError). JNI symbols are bound by class + method name.
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}
# The Kotlin objects that declare the `external fun` JNI methods (GPNative, View3DNative):
# keep the class and its members, including @JvmStatic bridges.
-keep class com.smitnk.projectgrease.nativebridge.GPNative { *; }
-keep class com.smitnk.projectgrease.nativebridge.View3DNative { *; }
# Native code only calls FindClass("java/lang/String") (platform class), no app classes via
# FindClass/GetMethodID. If JNI callbacks into app classes are added, keep them here.
