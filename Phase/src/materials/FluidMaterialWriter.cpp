/*
 * FluidMaterialWriter.cpp
 *
 *  Created on: 3 déc. 2026
 *      Author: lauretn
 */

#include "materials/FluidMaterialWriter.hpp"
#include "materials/LuxCoreMaterialOutput.hpp"
#include <iomanip>

#include <algorithm>
#include <sstream>
#include <boost/filesystem.hpp>

#include "libDartBase.h"
#include "libDartEnv.h"
#include "PhaseProperty.hpp"
#include "PhaseUtils.hpp"
#include "containers/air/AirPhaseFunction.hpp"

namespace phase {

FluidMaterialWriter::FluidMaterialWriter(	const OpticalFactorsTextureWriter & opticalFactorsWriter) :
		_opticalFactorsWriter(opticalFactorsWriter) {}

void FluidMaterialWriter::processAll(	PhaseGeneralParametersDTO & genDTO) const {
	if (!genDTO._volumesMaterials.airMultiFunctions.empty()) {
		cout << " - Processing of Air Phase Functions" << endl;
		for (const std::shared_ptr<phsdata::AirFunction> & airFunction : genDTO._volumesMaterials.airMultiFunctions) {
			treat(genDTO, *airFunction);
		}
		cout << " - End of Processing of Air Phase Functions" << endl;
	}
}

void FluidMaterialWriter::writeLuxCoreHenyeyGreensteinMaterial(PhaseGeneralParametersDTO & genDTO, const std::string & keyRootVol, const AirPhaseFunction & apf, const AirHenleyGreenstein & henyeyGreensteinLaw) const {
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "type", "homogeneous_TTHG");
	const vector<CoefficientHenleyGreenstein> coefficients = henyeyGreensteinLaw.getCoefficients();
	const unsigned int nbBands = genDTO.numberOfSpectralBands;
	auto aValue = [&coefficients](unsigned int sbi) { return coefficients[sbi].getCoefficientA(); };
	auto g1Value = [&coefficients](unsigned int sbi) { return coefficients[sbi].getCoefficientG1(); };
	auto g2Value = [&coefficients](unsigned int sbi) { return -coefficients[sbi].getCoefficientG2(); };
	auto absorptionValue = [&apf](unsigned int sbi) { const double albedo = apf.getAlbedoForBand(sbi); return (1.0 - albedo) * apf.getSigmaForBand(sbi); };
	auto scatteringValue = [&apf](unsigned int sbi) { return apf.getAlbedoForBand(sbi) * apf.getSigmaForBand(sbi); };
	std::ostringstream aCoeffStream, g1CoeffStream, g2CoeffStream, absorptionStream, scatteringStream;
	aCoeffStream << setprecision(15);
	luxcore::appendPerBandDuplicated(aCoeffStream, nbBands, aValue);
	g1CoeffStream << setprecision(15);
	luxcore::appendPerBandDuplicated(g1CoeffStream, nbBands, g1Value);
	g2CoeffStream << setprecision(15);
	luxcore::appendPerBandDuplicated(g2CoeffStream, nbBands, g2Value);
	absorptionStream << setprecision(15);
	luxcore::appendPerBandDuplicated(absorptionStream, nbBands, absorptionValue);
	scatteringStream << setprecision(15);
	luxcore::appendPerBandDuplicated(scatteringStream, nbBands, scatteringValue);

	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "asymmetry1", g1CoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "asymmetry2", g2CoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "factor", aCoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "multiscattering", "1");
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "absorption", absorptionStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "scattering", scatteringStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "ior", "1");
}

void FluidMaterialWriter::writeLuxCoreRayleighMaterial(PhaseGeneralParametersDTO & genDTO, const std::string & keyRootVol, const AirPhaseFunction & apf, const AirRayleigh & rayleighLaw) const {
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "type", "homogeneous_Rayleigh");
	const vector<CoefficientRayleigh> coefficients = rayleighLaw.getCoefficients();
	const unsigned int nbBands = genDTO.numberOfSpectralBands;
	auto aValue = [&coefficients](unsigned int sbi) { return coefficients[sbi].getCoefficientA(); };
	auto cValue = [&coefficients](unsigned int sbi) { return coefficients[sbi].getCoefficientC(); };
	auto absorptionValue = [&apf](unsigned int sbi) { const double albedo = apf.getAlbedoForBand(sbi); return (1.0 - albedo) * apf.getSigmaForBand(sbi); };
	auto scatteringValue = [&apf](unsigned int sbi) { return apf.getAlbedoForBand(sbi) * apf.getSigmaForBand(sbi); };
	std::ostringstream aCoeffStream, cCoeffStream, absorptionStream, scatteringStream;
	aCoeffStream << setprecision(15);
	luxcore::appendPerBandDuplicated(aCoeffStream, nbBands, aValue);
	cCoeffStream << setprecision(15);
	luxcore::appendPerBandDuplicated(cCoeffStream, nbBands, cValue);
	absorptionStream << setprecision(15);
	luxcore::appendPerBandDuplicated(absorptionStream, nbBands, absorptionValue);
	scatteringStream << setprecision(15);
	luxcore::appendPerBandDuplicated(scatteringStream, nbBands, scatteringValue);

	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "A", aCoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "C", cCoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "multiscattering", "1");
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "absorption", absorptionStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "scattering", scatteringStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "ior", "1");
}

void FluidMaterialWriter::writeLuxCoreMaterial(	PhaseGeneralParametersDTO & genDTO,
							const AirPhaseFunction & apf,
								unsigned int index,
							const phsdata::AirFunction * airFunction) const {
	std::ostringstream keyRootVol;
	keyRootVol << "scene.op.volumes." << "fluid_" <<  index << ".";
	const shared_ptr<AirLaw> airLaw = apf.getAirLaw();
		genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol.str() + "generator", "phase");
		if (airLaw->getType() == 0) {
			writeLuxCoreHenyeyGreensteinMaterial(genDTO, keyRootVol.str(), apf, *(std::dynamic_pointer_cast<AirHenleyGreenstein>(airLaw)));
		} else {
			writeLuxCoreRayleighMaterial(genDTO, keyRootVol.str(), apf, *(std::dynamic_pointer_cast<AirRayleigh>(airLaw)));
		}

		if (airFunction != nullptr && airFunction->useMultiplicativeFactorForLUT && airFunction->nodeMultiplicativeFactor.is_initialized()) {
			const phsdata::MultiplicativeFactorList & mfl = *airFunction->nodeMultiplicativeFactor;
			bool useOpticalFactorMatrix = mfl.useSameOpticalFactorMatrixForAllBands && mfl.bandCommonOpticalFactors.is_initialized();
			if (!useOpticalFactorMatrix) {
				const unsigned int nbFactors = std::min<unsigned int>(genDTO.numberOfSpectralBands, mfl.factors.size());
				for (unsigned int sbi = 0; sbi < nbFactors && !useOpticalFactorMatrix; sbi++)
					useOpticalFactorMatrix = mfl.factors[sbi]->useOpticalFactorMatrix && mfl.factors[sbi]->opticalFactorMatrix.is_initialized();
			}
			if (useOpticalFactorMatrix) {
				const std::string textureName = "f" + std::to_string(index) + "OF";
				const boost::filesystem::path outputDir = boost::filesystem::path(DartEnv::getCurrentSimulationOutputPath()) / PhaseUtils::getOutputFolder();
				if (_opticalFactorsWriter.writeTexture(genDTO, textureName, mfl, outputDir.string()))
					genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol.str() + "opticalFactors", textureName);
			}
		}
}

void FluidMaterialWriter::treat(PhaseGeneralParametersDTO & genDTO,
							const phsdata::AirFunction & airFunction) const {
	AirPhaseFunction apf;
	apf.readFileData(genDTO.lowerBandWavelength, genDTO.upperBandWavelength, airFunction);
	writeLuxCoreMaterial(genDTO, apf, airFunction.indexFunction, &airFunction);
}

} // namespace phase
