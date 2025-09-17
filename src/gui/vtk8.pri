
defined(VTK_MAJOR_VER){
message("vtkver is not defined")
}



isEmpty(VTK_NO_VER_SUFFIX) {
    VTK_VERV_SUFFIX=-$${VTK_MAJOR_VER}
}

LIBS +=  \
     -lvtkChartsCore$$VTK_VERV_SUFFIX \
     -lvtkCommonCore$$VTK_VERV_SUFFIX \
     -lvtkCommonDataModel$$VTK_VERV_SUFFIX \
     -lvtkCommonExecutionModel$$VTK_VERV_SUFFIX \
     -lvtkCommonMath$$VTK_VERV_SUFFIX \
     -lvtkCommonMisc$$VTK_VERV_SUFFIX \
     -lvtkCommonTransforms$$VTK_VERV_SUFFIX \
     -lvtkFiltersCore$$VTK_VERV_SUFFIX \
     -lvtkFiltersGeneral$$VTK_VERV_SUFFIX \
     -lvtkFiltersSources$$VTK_VERV_SUFFIX \
     -lvtkGUISupportQt$$VTK_VERV_SUFFIX \
     -lvtkImagingHybrid$$VTK_VERV_SUFFIX \
     -lvtkIOImage$$VTK_VERV_SUFFIX \
     -lvtkIOExport$$VTK_VERV_SUFFIX \
     -lvtkIOExportOpenGL2$$VTK_VERV_SUFFIX \
     -lvtkIOGeometry$$VTK_VERV_SUFFIX \
     -lvtkIOLegacy$$VTK_VERV_SUFFIX \
     -lvtkIOPLY$$VTK_VERV_SUFFIX \
     -lvtkIOCore$$VTK_VERV_SUFFIX \
	 -lvtkIOOggTheora$$VTK_VERV_SUFFIX \
     -lvtkIOXML$$VTK_VERV_SUFFIX \
     -lvtkInteractionStyle$$VTK_VERV_SUFFIX \
     -lvtkRenderingAnnotation$$VTK_VERV_SUFFIX \
     -lvtkRenderingContext2D$$VTK_VERV_SUFFIX \
     -lvtkRenderingContextOpenGL2$$VTK_VERV_SUFFIX \
     -lvtkRenderingGL2PSOpenGL2$$VTK_VERV_SUFFIX \
     -lvtkRenderingFreeType$$VTK_VERV_SUFFIX \
	 -lvtkRenderingOpenGL2$$VTK_VERV_SUFFIX \
	 -lvtkRenderingQt$$VTK_VERV_SUFFIX \
     -lvtkRenderingCore$$VTK_VERV_SUFFIX \
     -lvtkViewsContext2D$$VTK_VERV_SUFFIX \
	 -lvtkogg$$VTK_VERV_SUFFIX \

win32{
LIBS += \
   -lvtkIOMovie$$VTK_VERV_SUFFIX \
}
