/*
 * FluidMaterialWriter.hpp
 *
 *  Fluid (air phase function) counterpart of the surface MaterialWriters:
 *  moved out of the old treatFluid (Phase.cpp). One scene.op.volumes.fluid_<i>
 *  entry per fluid: the XML fluids (genDTO._volumesMaterials.airMultiFunctions)
 *  plus the BOA molecule/aerosol ones processed locally in processingAtmosphere
 *  (which carry no phsdata and simply get no optical-factors texture).
 */

#ifndef INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_
#define INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_

#include <fstream>
#include <vector>

#include "PhaseDTOs.hpp"
#include "../../librairieDart/include/mapping/PhaseKeyMappingGenerator.hpp"
#include "opticalfactors/OpticalFactorsTextureWriter.hpp"
#include "containers/air/AirRayleigh.hpp"
#include "containers/air/AirHenleyGreenstein.hpp"

class AirPhaseFunction;
namespace phsdata { class AirFunction; }

namespace phase {

class FluidMaterialWriter {
public:
	FluidMaterialWriter(	const OpticalFactorsTextureWriter & opticalFactorsWriter);

	void processAll(	PhaseGeneralParametersDTO & genDTO) const;

	// LuxCore volume keys of one air phase function (old treatFluid loop body).
	// Public so processingAtmosphere can write the BOA air functions locally.
	// airFunction is the v6 phsdata storage of the XML fluid (nullptr for the
	// BOA atmosphere functions, processed locally in processingAtmosphere);
	// index is the output index (airFunction->indexFunction for XML fluids, the
	// BOA local counter for the atmosphere functions).
	void writeLuxCoreMaterial(	PhaseGeneralParametersDTO & genDTO,
								const AirPhaseFunction & apf,
								unsigned int index,
								const phsdata::AirFunction * airFunction) const;

private:
	void treat(	PhaseGeneralParametersDTO & genDTO,
				const phsdata::AirFunction & airFunction) const;

	void writeLuxCoreRayleighMaterial(	PhaseGeneralParametersDTO & genDTO,
										const std::string & keyRootVol,
										const AirPhaseFunction & apf,
										const AirRayleigh & rayleighLaw) const;
	void writeLuxCoreHenyeyGreensteinMaterial(	PhaseGeneralParametersDTO & genDTO,
												const std::string & keyRootVol,
												const AirPhaseFunction & apf,
												const AirHenleyGreenstein & henyeyGreensteinLaw) const;

	const OpticalFactorsTextureWriter & _opticalFactorsWriter;
};

} // namespace phase

#endif /* INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_ */
