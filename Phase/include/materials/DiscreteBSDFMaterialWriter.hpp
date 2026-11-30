/*
 * DiscreteBSDFMaterialWriter.hpp
 *
 *  Created on: 26 nov. 2026
 *      Author: lauretn
 */

#ifndef INCLUDE_MATERIALS_DISCRETEBSDFMATERIALWRITER_HPP_
#define INCLUDE_MATERIALS_DISCRETEBSDFMATERIALWRITER_HPP_

#include <vector>
#include <string>
#include <fstream>
#include <memory>

#include "GeneralDef.hpp"
#include "PhaseDTOs.hpp"
#include "PhaseProperty.hpp"
#include "PhaseStructure.hpp"
#include "PhaseUtils.hpp"
#include "libDartEnv.h"
#include "../../librairieDart/include/mapping/PhaseKeyMappingGenerator.hpp"
#include "containers/NearestDirections.hpp"
#include "containers/phaseModel/OpticalPropertyParameters.hpp"
#include "database/model/PhaseExternDatabaseParameters.hpp"

using namespace std;

/* Header-only computation core moved from phaseExtern/PhaseExternComputation
 * (item 33): the DiscreteBSDF (PhaseExtern) material is now a MaterialWriter. */
namespace phase {
class DiscreteBSDFMaterialWriter {
public:
	// LuxCore material name (the part after "scene.materials."): shared with
	// SurfaceMaterialProcessor so mixed/specular materials can reference this material.
	static std::string getMaterialName(unsigned int indexFunction);

	bool treat(	const phsdata::SurfaceFunction & sf,
				PhaseGeneralParametersDTO & genDTO,
				const std::vector<bool> & useSpectralIrradianceForReflectance,
				unsigned int materialIndex,
				PhaseKeyMappingGenerator & pkmg,
				std::ofstream & outCoeffSpecProperties) const;

	// Writes the LuxCore scene keys of a DiscreteBSDF (PhaseExtern) material:
	// type, dataBase (binary phase-function file) and generator.
	void writeLuxCoreMaterial(	const phsdata::DiscreteBSDF & d,
								PhaseGeneralParametersDTO & genDTO) const;

private:
	void computePhaseExternForBand(	const unsigned int& spectralBandIndex,
									shared_ptr<DirectionnalPhaseExternDatabaseParameters> & phaseExternPropertyParameters,
									const std::vector<DirectionCartesienne> & listDirections,
									PhaseExternProperty & phaseExternProperty) const;

	void writePhaseExternProperties(const unsigned int& modelIndex,
								const std::string & modelName,
								const unsigned int& spectralBandIndex,
								PhaseKeyMappingGenerator & pkmg,
								std::ofstream & outCoeffSpecProperties) const;


	void computePhaseExternPerDirections(	const unsigned int & spectralBandIndex,
											vector<PhaseExternProperty> & peProperties,
											PhaseKeyMappingGenerator & pkmg,
											std::ofstream & outCoeffSpecProperties,
											PhaseGeneralParametersDTO & genDTO,
											const std::vector<DirectionCartesienne> & listDirections) const;

	void computeInterpolationDirectionIncident(	const std::vector<DirectionCartesienne> & listDirections,
												const int numDirIncident,
												const int numDirVisee,
												vector<PhaseExternProperty> & peProperties,
												NearestDirections & nearDirVisee,
												PhaseExternProperty & interpolatedPhaseExtern) const;

	void interpoleDartDirectionWithNearDirection(	const DirectionCartesienne & dartDirection,
													vector<PhaseExternProperty> & peProperties,
													const NearestDirections & nearDirVisee,
													PhaseExternProperty & interpolatedDirection) const;


	void interpoleDartDirectionWithNearDirectionIncident(	const DirectionCartesienne & dartDirection,
															const vector<PhaseExternProperty> & peProperties,
															const NearestDirections & nearDirVisee,
															PhaseExternProperty & interpolatedDirection) const;


	/**
	 * Recupere toutes les directions incidentes correspondant a une direction de visee
	 */
	void getVectorOfAllIncidentDirectionForView(const PhaseExternProperty & dirView,
												const vector<PhaseExternProperty> & peProperties,
												vector<PhaseExternProperty> & incidentDirectionsForView) const;

	/**
		 * Recupere toutes les directions visee correspondant a une direction incidente
		 */
	void getVectorOfAllViewDirectionForIncident(const PhaseExternProperty & dirIncident,
												const vector<PhaseExternProperty> & peProperties,
												vector<PhaseExternProperty> & ViewDirectionsForIncident) const;

	void checkIfIsNearDirection(const DirectionCartesienne & dartDirection,
								const unsigned int & numPhaseExternDirection,
								NearestDirections & nearDirVisee,
								const PhaseExternProperty & pe) const;

	void checkIfIsNearDirectionIncident(const DirectionCartesienne & dartDirection,
										const unsigned int & numPhaseExternDirection,
										NearestDirections & nearDirIncident,
										const PhaseExternProperty & pe) const;

	NearestDirections::Corners getCorner(	const double & dartTheta,
											const double & dartPhi,
											const double & dbTheta,
											const double & dbPhi) const;

	Vecteur<double> convertiDirectionPolaireEnCartesien(const double & theta,
														const double & phi,
														const DirectionRoot::Unit & unit) const;

	/**
	 * 1 fichier par bande, comme les autres ?
	 */
	void openPhaseExternWriteFileForModel(	const unsigned int & modelIndex,
											const string & modelName) const;

	/* BODY
	 * DE LA FORME
	 * [directionViewIndex, directionIncidentIndex, reflectance, directTransmittacne, diffuseTransmittance]
	 * CE QUI DONNE
	 * [unsigned int, unsigned int, double, double, double]
	 */
	void writeInterpolatedPhaseFunctionToBinaryFile(	const PhaseExternProperty & phaseProperty,
																				const unsigned int & numDirVisee,
																				const unsigned int & numDirIncident) const;

	/**
	 * HEADER:
	 * [modelIndex, spectralBandIndex, numberOfValues]
	 * [unsigned int, unsigned int, unsigned int]
	 */
	void writeBinaryHeader(const unsigned int & numberOfValues) const;

	void computePhaseExtern_MultiDirection(	OpticalPropertyParameters & phaseExternPropertyParameters,
											PhaseKeyMappingGenerator & pkmg,
											std::ofstream & outCoeffSpecProperties,
											PhaseGeneralParametersDTO & genDTO,
											const std::vector<DirectionCartesienne> & listDirections) const;

	mutable ofstream _binaryFile;
};
} // namespace phase

#endif /* INCLUDE_MATERIALS_DISCRETEBSDFMATERIALWRITER_HPP_ */
