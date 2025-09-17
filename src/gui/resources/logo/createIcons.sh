#!/bin/bash -eu 

SRCSVG=$1
SRCPNG=${SRCSVG%%.svg}.png
inkscape -z -w 1024 -h 1024 $SRCSVG -o $SRCPNG

RESOS="16 32 48 128 256"
PNGFILES=""

for reso in $RESOS
do
	convert -resize ${reso}x${reso} $SRCPNG ${reso}.png
	PNGFILES="$PNGFILES ${reso}.png"
done

#convert -resize 16x16  $SRCPNG 16.png
#convert -resize 32x32  $SRCPNG 32.png
#convert -resize 48x48  $SRCPNG 48.png
#convert -resize 256x256  $SRCPNG 256.png
#convert 16.png 32.png 48.png 256.png ${SRCPNG%.*}.ico

# windows and mac icons
convert $PNGFILES ${SRCPNG%.*}.ico
png2icns ${SRCPNG%.*}.icns $PNGFILES

rm $PNGFILES

