set(BUILD_SHARED_LIBS OFF)

if (MSVC)
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
	set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF) #Jolt is using its own flags to control this.
endif()

add_executable(CozyMarble
 "Include/Core/cmGameServices.h"
 "Include/Feature/Camera/cmGameCamera.h"
 "Include/Physics/cmPhysicsService.h"
 "Include/Physics/cmObjectLayers.h"
 "Include/Physics/cmMotionType.h"
 "Include/Physics/cmObjectLayerPairFilter.h"
 "Include/Physics/cmBroadPhaseLayers.h"
 "Include/Physics/cmBroadPhaseLayerInterface.h"
 "Include/Physics/cmContactListener.h"
 "Include/Physics/cmBodyActivationListener.h"
 "Include/Physics/cmObjectVsBroadPhaseLayerFilter.h"
 "Include/Physics/cmPhysicsDebugRenderer.h"
 "Include/System/cmPhysicsSystem.h"
 "Include/System/cmCozyMarbleSystem.h"
 "Include/System/Editor/cmEditorGameComponentInspectorPanel.h"
 "Include/System/Scene/cmSceneSystem.h"
 "Include/Scene/Component/cmSphereShapeComponent.h"
 "Include/Scene/Component/cmBoxShapeComponent.h"
 "Include/Scene/Component/cmRigidbodyComponent.h"
 "Include/Scene/Component/cmPhysicsBodyComponent.h"

 "Source/Core/cmCozyMarble.cpp"
 "Source/Core/cmGameServices.cpp"
 "Source/Feature/Camera/cmGameCamera.cpp"
 "Source/Physics/cmPhysicsService.cpp"
 "Source/System/cmPhysicsSystem.cpp"
 "Source/System/cmCozyMarbleSystem.cpp"
 "Source/System/Editor/cmEditorGameComponentInspectorPanel.cpp"
 "Source/System/Scene/cmSceneSystem.cpp"
)

target_include_directories(CozyMarble PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Include")

add_subdirectory("ThirdParty/GCE")
target_link_libraries(CozyMarble PRIVATE Engine)

# Enable this time to time.
# gce_enable_strict_warnings(CozyMarble)

# Configure Jolt.
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(USE_ASSERTS ON CACHE BOOL "" FORCE)
    set(GENERATE_DEBUG_SYMBOLS ON CACHE BOOL "" FORCE)
    set(PROFILER_IN_DEBUG_AND_RELEASE ON CACHE BOOL "" FORCE)
    set(CPP_RTTI_ENABLED ON CACHE BOOL "" FORCE)
    message("CozyMarble: Configuring Jolt for debug build.")
else()
    set(USE_ASSERTS OFF CACHE BOOL "" FORCE)
    set(GENERATE_DEBUG_SYMBOLS OFF CACHE BOOL "" FORCE)
    set(PROFILER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
    set(CPP_RTTI_ENABLED ON CACHE BOOL "" FORCE)
    message("CozyMarble: Configuring Jolt for release build.")
endif()

set(DOUBLE_PRECISION ON CACHE BOOL "" FORCE)

add_subdirectory("ThirdParty/JoltPhysics/Build" SYSTEM)
target_link_libraries(CozyMarble PRIVATE Jolt)