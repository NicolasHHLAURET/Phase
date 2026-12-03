/*
 * FluidMaterialWriter.hpp
 *
 *  Fluid (air phase function) counterpart of the surface MaterialWriters:
 *  moved out of the old treatFluid (Phase.cpp). One scene.op.volumes.fluid_<i>
 *  entry per AirPhaseFunction: the XML fluids (populated from
 *  genDTO._volumesMaterials.airMultiFunctions) plus the BOA molecule/aerosol
 *  ones appended by processingAtmosphere (which carry no phsdata and simply
 *  get no optical-factors texture).
 */

#ifndef INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_
#define INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_

#include <fstream>
#include <vector>

#include "PhaseDTOs.hpp"
#include "../../librairieDart/include/mapping/PhaseKeyMappingGenerator.hpp"
#include "opticalfactors/OpticalFactorsTextureWriter.hpp"

class AirPhaseFunction;

namespace phase {

class FluidMaterialWriter {
public:
	FluidMaterialWriter(	const OpticalFactorsTextureWriter & opticalFactorsWriter);

	void processAll(	PhaseGeneralParametersDTO & genDTO,
					PhaseKeyMappingGenerator & pkmg,
					std::ofstream & outCoeffSpecProperties,
					std::vector<AirPhaseFunction> & airPhaseFunctions) const;

	// LuxCore volume keys of one air phase function (old treatFluid loop body).
	// Public so processingAtmosphere can treat the BOA air functions locally.
	void treat(	PhaseGeneralParametersDTO & genDTO,
				AirPhaseFunction & apf) const;

private:
	const OpticalFactorsTextureWriter & _opticalFactorsWriter;
};

} // namespace phase

#endif /* INCLUDE_MATERIALS_FLUIDMATERIALWRITER_HPP_ */
