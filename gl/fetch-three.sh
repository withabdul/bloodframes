#!/bin/sh
set -e
cd "$(dirname "$0")/vendor"
fetch() {
    [ -f "$1" ] && echo "$2  $1" | sha256sum -c - >/dev/null 2>&1 && return
    mkdir -p "$(dirname "$1")"
    curl -fsSL "$3" -o "$1.part"
    echo "$2  $1.part" | sha256sum -c - >/dev/null
    mv "$1.part" "$1"
}
cdn=https://cdn.jsdelivr.net/npm
fetch three/0.170.0/three.module.js ce1fa418de16a19495a9f72495580e3015d7745c296d3ce0485897f902ddedfb $cdn/three@0.170.0/build/three.module.js
fetch three/0.188.0/three.module.js 39285d39d35cc2200d6f702a4ecdd72289ee905fdc47efee823b3b254221e25d $cdn/three@0.188.0/build/three.module.js
fetch three/0.188.0/three.core.js d1b39908842386771ba74ea324af1e0e9778f9c3667a95fb2e4bef07038519a7 $cdn/three@0.188.0/build/three.core.js
fetch three/0.188.0/jsm/loaders/GLTFLoader.js 717f702725ebd3b22b5af22f89695b6389b4e0d9c8b5c30ac2a1031f1ed4a671 $cdn/three@0.188.0/examples/jsm/loaders/GLTFLoader.js
fetch three/0.188.0/jsm/utils/BufferGeometryUtils.js fd5a27dce7880979e264b79395d35f123a86835a9ef5b90dc5b4db697abc40c6 $cdn/three@0.188.0/examples/jsm/utils/BufferGeometryUtils.js
fetch three/0.188.0/jsm/utils/SkeletonUtils.js b1632a703206c3d830de9fcbe515696770d04b71a15ee6b50afa6d2c3298c86f $cdn/three@0.188.0/examples/jsm/utils/SkeletonUtils.js
fetch models/CesiumMan.glb b7001eaeea8254bd44773bcd247e78696d94169388fbb2a1800fc69434e777d9 https://raw.githubusercontent.com/KhronosGroup/glTF-Sample-Assets/main/Models/CesiumMan/glTF-Binary/CesiumMan.glb
