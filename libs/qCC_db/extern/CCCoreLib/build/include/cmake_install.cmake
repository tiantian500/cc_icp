# Install script for directory: /home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/usr/local")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/CCCoreLib" TYPE FILE FILES
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/AutoSegmentationTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/BoundingBox.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCConst.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCCoreLib.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCGeom.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCMath.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCMiscTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCPlatform.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCShareable.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCToolbox.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CCTypes.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ChamferDistanceTransform.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/CloudSamplingTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ConjugateGradient.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Delaunay2dMesh.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/DgmOctree.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/DgmOctreeReferenceCloud.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/DistanceComputationTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ErrorFunction.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/FastMarching.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/FastMarchingForPropagation.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Garbage.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericCloud.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericDistribution.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericIndexedCloud.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericIndexedCloudPersist.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericIndexedMesh.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericMesh.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericOctree.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericProgressCallback.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GenericTriangle.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GeometricalAnalysisTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/GridAndMeshIntersection.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Grid3D.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Jacobi.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/KdTree.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Kriging.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/LocalModel.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ManualSegmentationTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/MathTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/MeshSamplingTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Neighbourhood.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/NormalDistribution.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ParallelSort.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/PointCloud.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/PointCloudTpl.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/PointProjectionTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/Polyline.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/RayAndBox.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ReferenceCloud.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/RegistrationTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/SaitoSquaredDistanceTransform.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ScalarField.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/ScalarFieldTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/SimpleMesh.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/SimpleTriangle.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/SquareMatrix.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/StatisticalTestingTools.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/TrueKdTree.h"
    "/home/tt110/Study/CloudCompare/libs/qCC_db/extern/CCCoreLib/include/WeibullDistribution.h"
    )
endif()

