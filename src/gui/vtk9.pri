
# VTK later than 9 appends "d" in debug build in windows.


CONFIG(debug,debug|release) {win32{ D=d }}

isEmpty(VTK_NO_VER_SUFFIX) {
    VTK_VER_SUFFIX=-$${VTK_MAJOR_VER}$${D}
}

LIBS += \
  -lvtkChartsCore$$VTK_VER_SUFFIX \
  -lvtkCommonColor$$VTK_VER_SUFFIX \
  -lvtkCommonComputationalGeometry$$VTK_VER_SUFFIX \
  -lvtkCommonCore$$VTK_VER_SUFFIX \
  -lvtkCommonDataModel$$VTK_VER_SUFFIX \
  -lvtkCommonExecutionModel$$VTK_VER_SUFFIX \
  -lvtkCommonMath$$VTK_VER_SUFFIX \
  -lvtkCommonMisc$$VTK_VER_SUFFIX \
  -lvtkCommonTransforms$$VTK_VER_SUFFIX \
  -lvtkCommonSystem$$VTK_VER_SUFFIX \
  -lvtkDICOMParser$$VTK_VER_SUFFIX \
  -lvtkFiltersCore$$VTK_VER_SUFFIX \
  -lvtkFiltersExtraction$$VTK_VER_SUFFIX \
  -lvtkFiltersGeneral$$VTK_VER_SUFFIX \
  -lvtkFiltersGeometry$$VTK_VER_SUFFIX \
  -lvtkFiltersHybrid$$VTK_VER_SUFFIX \
  -lvtkFiltersModeling$$VTK_VER_SUFFIX \
  -lvtkFiltersStatistics$$VTK_VER_SUFFIX \
  -lvtkFiltersSources$$VTK_VER_SUFFIX \
  -lvtkGUISupportQt$$VTK_VER_SUFFIX \
  -lvtkImagingColor$$VTK_VER_SUFFIX \
  -lvtkImagingCore$$VTK_VER_SUFFIX \
  -lvtkImagingFourier$$VTK_VER_SUFFIX \
  -lvtkImagingGeneral$$VTK_VER_SUFFIX \
  -lvtkImagingHybrid$$VTK_VER_SUFFIX \
  -lvtkImagingSources$$VTK_VER_SUFFIX \
  -lvtkInfovisCore$$VTK_VER_SUFFIX \
  -lvtkInteractionStyle$$VTK_VER_SUFFIX \
  -lvtkInteractionWidgets$$VTK_VER_SUFFIX \
  -lvtkIOCore$$VTK_VER_SUFFIX \
  -lvtkIOExport$$VTK_VER_SUFFIX \
  -lvtkIOExportGL2PS$$VTK_VER_SUFFIX \
  -lvtkIOImage$$VTK_VER_SUFFIX \
  -lvtkIOGeometry$$VTK_VER_SUFFIX \
  -lvtkIOLegacy$$VTK_VER_SUFFIX \
  -lvtkIOOggTheora$$VTK_VER_SUFFIX \
  -lvtkIOPLY$$VTK_VER_SUFFIX \
  -lvtkIOXML$$VTK_VER_SUFFIX \
  -lvtkIOXMLParser$$VTK_VER_SUFFIX \
  -lvtkParallelCore$$VTK_VER_SUFFIX \
  -lvtkParallelDIY$$VTK_VER_SUFFIX \
  -lvtkRenderingAnnotation$$VTK_VER_SUFFIX \
  -lvtkRenderingContext2D$$VTK_VER_SUFFIX \
  -lvtkRenderingContextOpenGL2$$VTK_VER_SUFFIX \
  -lvtkRenderingCore$$VTK_VER_SUFFIX \
  -lvtkRenderingFreeType$$VTK_VER_SUFFIX \
  -lvtkRenderingGL2PSOpenGL2$$VTK_VER_SUFFIX \
  -lvtkRenderingSceneGraph$$VTK_VER_SUFFIX \
  -lvtkRenderingOpenGL2$$VTK_VER_SUFFIX \
  -lvtkRenderingQt$$VTK_VER_SUFFIX \
  -lvtkRenderingUI$$VTK_VER_SUFFIX \
  -lvtkRenderingVolume$$VTK_VER_SUFFIX \
  -lvtkRenderingVtkJS$$VTK_VER_SUFFIX \
  -lvtkdoubleconversion$$VTK_VER_SUFFIX \
  -lvtkexpat$$VTK_VER_SUFFIX \
  -lvtkfreetype$$VTK_VER_SUFFIX \
  -lvtkglew$$VTK_VER_SUFFIX \
  -lvtkgl2ps$$VTK_VER_SUFFIX \
  -lvtkjpeg$$VTK_VER_SUFFIX \
  -lvtkjsoncpp$$VTK_VER_SUFFIX \
  -lvtkloguru$$VTK_VER_SUFFIX \
  -lvtklz4$$VTK_VER_SUFFIX \
  -lvtklzma$$VTK_VER_SUFFIX \
  -lvtkmetaio$$VTK_VER_SUFFIX \
  -lvtkpng$$VTK_VER_SUFFIX \
  -lvtkpugixml$$VTK_VER_SUFFIX \
  -lvtksys$$VTK_VER_SUFFIX \
  -lvtktiff$$VTK_VER_SUFFIX \
  -lvtkzlib$$VTK_VER_SUFFIX \
  -lvtkViewsContext2D$$VTK_VER_SUFFIX \
  -lvtkViewsCore$$VTK_VER_SUFFIX \

win32{
LIBS += \
   -lVfw32 -lole32 -lMfplat -lMfreadwrite -lmfuuid \
   -lvtkIOMovie$$VTK_VER_SUFFIX \
   -lvtkogg$$VTK_VER_SUFFIX \
   -lvtktheora$$VTK_VER_SUFFIX \
   -lvtkfmt$$VTK_VER_SUFFIX \
   -lvtkRenderingHyperTreeGrid$$VTK_VER_SUFFIX \
   -lvtkFiltersHyperTree$$VTK_VER_SUFFIX \

}
