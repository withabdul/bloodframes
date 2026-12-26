#!/bin/sh
set -e
cd "$(dirname "$0")"
mkdir -p vendor/gsap
fetch() {
    curl -fsSL "https://cdn.jsdelivr.net/npm/gsap@3.15.1/dist/$1" -o "vendor/gsap/$1.part"
    echo "$2  vendor/gsap/$1.part" | sha256sum -c - >/dev/null
    mv "vendor/gsap/$1.part" "vendor/gsap/$1"
}
fetch gsap.min.js 3d1bea374ab1b703cc5c4105358eec63c4465efdc573931dc116e34a0a190c1b
fetch SplitText.min.js 7b299a6b26b36fd5ce1c0712f31d6d25f98f9a9860778c2d3a78ce8f880f2edf
fetch MotionPathPlugin.min.js 695284c76e8a558f37ffd45a98ea790ccc6769d636e53a86406e457b248108d4
