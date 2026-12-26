#!/bin/sh
set -e
cd "$(dirname "$0")"
mkdir -p assets

sky="if(lt(Y,H*0.6),1,0)"
sun="lt(hypot(X-W*0.64,Y-H*0.52),H*0.13)"
glow="exp(-hypot(X-W*0.64,Y-H*0.52)/(H*0.42))"
swell="(0.5+0.5*sin(Y*0.9/(0.35+3*max(Y-H*0.6,0)/H)+T*2.1+3*sin(X*0.012+T*0.8)))"
path="exp(-abs(X-W*0.64)/(W*0.05+W*0.35*max(Y-H*0.6,0)/H))"
sea() {
    red="$sky*(40+190*pow(Y/(H*0.6),2)+70*$glow+$sun*200)+(1-$sky)*(16+200*$path*pow($swell,3))"
    green="$sky*(48+84*pow(Y/(H*0.6),2)+50*$glow+$sun*74)+(1-$sky)*(44+118*$path*pow($swell,3)+16*$swell)"
    blue="$sky*(92+10*Y/(H*0.6)+$sun*40)+(1-$sky)*(66+58*$path*pow($swell,3)+20*$swell)"
    printf "format=gbrp,geq=r='min(255,%s)':g='min(255,%s)':b='min(255,%s)'" "$red" "$green" "$blue"
}

ffmpeg -y -loglevel error -f lavfi -i "color=c=black:s=1280x800:r=30:d=0.04" -vf "$(sea)" -frames:v 1 -update 1 assets/dusk.png
ffmpeg -y -loglevel error -f lavfi -i "color=c=black:s=960x600:r=30:d=3" -vf "$(sea),format=yuv420p" -c:v libx264 -crf 16 -preset fast assets/sea.mp4
ffmpeg -y -loglevel error \
    -f lavfi -i "sine=f=110:d=8" -f lavfi -i "sine=f=164.81:d=8" -f lavfi -i "sine=f=220.6:d=8" -f lavfi -i "sine=f=277.18:d=8" \
    -f lavfi -i "anoisesrc=c=brown:d=8:a=0.5:seed=7" \
    -filter_complex "[0]volume=0.8[a];[1]volume=0.45,tremolo=f=0.4:d=0.5[b];[2]volume=0.35,tremolo=f=0.25:d=0.6[c];[3]volume=0.2,tremolo=f=0.5:d=0.7[d];[4]lowpass=f=600,volume=0.5,tremolo=f=0.13:d=0.7[e];[a][b][c][d][e]amix=inputs=5:normalize=0,aecho=0.7:0.6:340|620:0.3|0.2,alimiter=limit=0.7[out]" \
    -map "[out]" -ac 2 -c:a aac -b:a 160k assets/tide.m4a
echo "assets ready"
