add_executable(phase
	src/Phase.cpp
	src/PhaseDAO.cpp
	src/PhaseDTOs.cpp
	src/PhaseProperty.cpp
	src/PhaseThermal.cpp
	src/PhaseUtils.cpp
	src/containers/NearestDirections.cpp
	src/containers/air/AirLaw.cpp
	src/containers/air/AirPhaseFunction.cpp
	src/database/atmosphereModel/AtmosphericDatabaseStructure.cpp
	src/fluorescence/FluorescenceMatrices.cpp
	src/foliar/FoliarComputation.cpp
	src/foliar/FoliarModel.cpp
	src/foliar/LADComputation.cpp
	src/inputs/PhaseIOAtmosphere.cpp
	src/inputs/PhaseIOProducts.cpp
	src/inputs/PhaseIOSettings.cpp
	src/inputs/PhaseIOSceneGeometry.cpp
	src/inputs/PhaseIODirections.cpp
	src/inputs/PhaseIOEmissionMaterial.cpp
	src/inputs/PhaseIOOpticalMaterial.cpp
	src/inputs/PhaseIOSources.cpp
	src/inputs/PhaseIOSpectralBands.cpp
	src/materials/DiscreteBSDFMaterialWriter.cpp
	src/materials/Hapke1981MaterialWriter.cpp
	src/materials/Hapke2012MaterialWriter.cpp
	src/materials/LambertianMaterialWriter.cpp
	src/materials/RPVMaterialWriter.cpp
	src/materials/SpecularMaterialWriter.cpp
	src/materials/MixedMaterialWriter.cpp
	src/materials/SurfaceMaterialProcessor.cpp
	src/materials/VegetationMaterialWriter.cpp
	src/materials/FluidMaterialWriter.cpp
	src/opticalfactors/OpticalFactorsTextureWriter.cpp
)

target_include_directories(phase PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(phase PRIVATE
	dart_base
	dart_geometry
	dart_env
	dart_document
	dart_core
	Boost::boost
	SOCI::Core
	SOCI::SQLite3
	SQLite::SQLite3
)

if(DART_WITH_NETCDF)
	target_compile_definitions(phase PRIVATE DART_WITH_NETCDF)
endif()
