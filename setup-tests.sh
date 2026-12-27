#!/bin/sh
set -e
cd "$(dirname "$0")"
for tool in curl sha256sum ffmpeg ffprobe; do
    command -v "$tool" >/dev/null 2>&1 || { echo "$tool is missing. Install it, then run this script again" >&2; exit 1; }
done
has_hash() { [ -f "$1" ] && echo "$2  $1" | sha256sum -c - >/dev/null 2>&1; }
fetch() {
    has_hash "$1" "$2" && return
    mkdir -p "$(dirname "$1")"
    curl -fsSL --retry 5 "$3" -o "$1.part" || { rm -f "$1.part"; echo "$3 could not be downloaded" >&2; exit 1; }
    has_hash "$1.part" "$2" || { rm -f "$1.part"; echo "$3 has a wrong hash, so it was deleted" >&2; exit 1; }
    mv "$1.part" "$1"
}
cdn=https://cdn.jsdelivr.net/npm
gsap=script/vendor/gsap
fetch $gsap/gsap.min.js 3d1bea374ab1b703cc5c4105358eec63c4465efdc573931dc116e34a0a190c1b $cdn/gsap@3.15.1/dist/gsap.min.js
fetch $gsap/SplitText.min.js 7b299a6b26b36fd5ce1c0712f31d6d25f98f9a9860778c2d3a78ce8f880f2edf $cdn/gsap@3.15.1/dist/SplitText.min.js
fetch $gsap/MotionPathPlugin.min.js 695284c76e8a558f37ffd45a98ea790ccc6769d636e53a86406e457b248108d4 $cdn/gsap@3.15.1/dist/MotionPathPlugin.min.js
echo "GSAP is ready"
players=script/vendor/players
fetch $players/anime4.iife.min.js 39e1e0b33dddbf1b1b3c58f241329cb8c5dad4c8b244e3aa1a7fd71dd8a3fa8c $cdn/animejs@4.0.2/lib/anime.iife.min.js
fetch $players/anime3.min.js b5ce1be3c3f530f192e0f2571d1942846096d66119cbada34bfdc912c4873f35 $cdn/animejs@3.2.2/lib/anime.min.js
fetch $players/lottie_light.min.js 23cd2c01be3d4da8bb664645d03afaff40879c62dc5f8dfe075ab3aa35c108f3 $cdn/lottie-web@5.12.2/build/player/lottie_light.min.js
echo "anime.js and Lottie are ready"
three=gl/vendor/three
fetch $three/0.170.0/three.module.js ce1fa418de16a19495a9f72495580e3015d7745c296d3ce0485897f902ddedfb $cdn/three@0.170.0/build/three.module.js
fetch $three/0.188.0/three.module.js 39285d39d35cc2200d6f702a4ecdd72289ee905fdc47efee823b3b254221e25d $cdn/three@0.188.0/build/three.module.js
fetch $three/0.188.0/three.core.js d1b39908842386771ba74ea324af1e0e9778f9c3667a95fb2e4bef07038519a7 $cdn/three@0.188.0/build/three.core.js
fetch $three/0.188.0/three.webgpu.js cf1021e078851e348be9d23a128a6bdf39a1691fa21f37ebd0a0fb762d89bbaa $cdn/three@0.188.0/build/three.webgpu.js
fetch $three/0.188.0/three.nodes.js b263a84f0545951c07f7d22929f6e1ddedaecefd9b683ba45353441bb8fdde18 $cdn/three@0.188.0/build/three.nodes.js
fetch $three/0.188.0/three.tsl.js 7239bf3ed3aa6d7ca720cb7fb7d518457f53633057e578b4b001114b5e4259f9 $cdn/three@0.188.0/build/three.tsl.js
fetch $three/0.188.0/jsm/tsl/display/BloomNode.js 1314707fb5164345e52c417dd344ed4e360676a574a414d9f1eec876d69c00c8 $cdn/three@0.188.0/examples/jsm/tsl/display/BloomNode.js
fetch $three/0.188.0/jsm/loaders/GLTFLoader.js 717f702725ebd3b22b5af22f89695b6389b4e0d9c8b5c30ac2a1031f1ed4a671 $cdn/three@0.188.0/examples/jsm/loaders/GLTFLoader.js
fetch $three/0.188.0/jsm/utils/BufferGeometryUtils.js fd5a27dce7880979e264b79395d35f123a86835a9ef5b90dc5b4db697abc40c6 $cdn/three@0.188.0/examples/jsm/utils/BufferGeometryUtils.js
fetch $three/0.188.0/jsm/utils/SkeletonUtils.js b1632a703206c3d830de9fcbe515696770d04b71a15ee6b50afa6d2c3298c86f $cdn/three@0.188.0/examples/jsm/utils/SkeletonUtils.js
fetch gl/vendor/models/CesiumMan.glb b7001eaeea8254bd44773bcd247e78696d94169388fbb2a1800fc69434e777d9 https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CesiumMan/glTF-Binary/CesiumMan.glb
echo "three.js and the test model are ready"
case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN*)
        sh gl/fetch-angle.sh
        sh gpu/fetch-wgpu.sh
        ;;
    *) echo "WebGL and WebGPU work on Windows only, so their libraries were not downloaded" ;;
esac
assets=samples/mercusuar/assets
[ -s $assets/dusk.png ] && [ -s $assets/sea.mp4 ] && [ -s $assets/tide.m4a ] || sh samples/mercusuar/make-assets.sh
echo "Sample assets are ready. Run: blood test"
