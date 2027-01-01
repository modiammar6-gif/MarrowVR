set -eu
N=/tmp/android-ndk-r27c
C=$N/toolchains/llvm/prebuilt/linux-x86_64/bin
G=$N/sources/android/native_app_glue
B=/tmp/android-15
L=lib/arm64-v8a
mkdir -p $L
cp /tmp/jni/arm64-v8a/*.so $L/
python3 crate.py
blender -b -t 3 --python-exit-code 1 -P bake.py
$C/aarch64-linux-android29-clang -fPIC -c $G/android_native_app_glue.c -o /tmp/glue.o
$C/aarch64-linux-android29-clang++ -std=c++20 -O3 -fPIC -shared -static-libstdc++ -s -iquote /tmp -I/tmp/glm-1.0.1 -I/tmp/prefab/modules/headers/include -I$G main.cpp /tmp/glue.o -L$L -lopenxr_loader -lEGL -lGLESv3 -landroid -llog -laaudio -Wl,-z,max-page-size=16384 -o $L/libmarrow.so
$B/aapt2 link --manifest AndroidManifest.xml -I /tmp/android-35/android.jar -o /tmp/base.apk
zip -q /tmp/base.apk $L/*.so
$B/zipalign -f 4 /tmp/base.apk /tmp/aligned.apk
test -f /tmp/debug.jks || keytool -genkeypair -keystore /tmp/debug.jks -storepass android -keypass android -alias debug -keyalg RSA -validity 3650 -dname CN=Debug
$B/apksigner sign --ks /tmp/debug.jks --ks-pass pass:android --out Marrow.apk /tmp/aligned.apk
$B/apksigner verify --verbose Marrow.apk
