set -eu
cd /tmp
fetch(){
 curl -fLsS "$1" -o "$2.zip"
 unzip -qo "$2.zip"
}
fetch https://dl.google.com/android/repository/build-tools_r35_linux.zip b
fetch https://dl.google.com/android/repository/platform-35_r02.zip p
fetch https://dl.google.com/android/repository/android-ndk-r27c-linux.zip n
fetch https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.49/openxr_loader_for_android-1.1.49.aar x
fetch https://codeload.github.com/g-truc/glm/zip/refs/tags/1.0.1 glm
base=https://dl.polyhaven.org/file/ph-assets/Models/gltf/1k/old_military_crate
curl -fLsS "$base/old_military_crate_1k.gltf" -o m0
curl -fLsS "https://dl.polyhaven.org/file/ph-assets/Models/gltf/8k/old_military_crate/old_military_crate.bin" -o m1
fetch https://codeload.github.com/KayKit-Game-Assets/KayKit-Character-Pack-Skeletons-1.0/zip/15b62b9bad122f72926c10fb14d622c73819fa54 sk
mkdir -p guns/Textures
for f in blaster-f.glb blaster-b.glb Textures/colormap.png; do
 curl -fLsS "https://raw.githubusercontent.com/shorepine/kenney/3694c6879e487c108f55677be7dd2ca75b07cc3b/3d/blaster/$f" -o "guns/$f"
done
