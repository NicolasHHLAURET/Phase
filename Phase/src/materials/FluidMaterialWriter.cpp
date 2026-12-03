/*
 * FluidMaterialWriter.cpp
 *
 *  Created on: 3 déc. 2026
 *      Author: lauretn
 */

#include "materials/FluidMaterialWriter.hpp"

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

void FluidMaterialWriter::processAll(	PhaseGeneralParametersDTO & genDTO,
							PhaseKeyMappingGenerator & pkmg,
							std::ofstream & outCoeffSpecProperties,
							std::vector<AirPhaseFunction> & airPhaseFunctions) const {
	pkmg.setTypeFonctionDePhase(globalReferences::AIR_FP);
	if (!airPhaseFunctions.empty()) {
		cout << " - Processing of Air Phase Functions" << endl;
		for (AirPhaseFunction & apf : airPhaseFunctions) {
			treat(genDTO, apf);
		}
		cout << " - End of Processing of Air Phase Functions" << endl;
	}
}

void FluidMaterialWriter::writeLuxCoreHenyeyGreensteinMaterial(PhaseGeneralParametersDTO & genDTO, const std::string & keyRootVol, const AirPhaseFunction & apf, const AirHenleyGreenstein & henyeyGreensteinLaw) const {
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "type", "homogeneous_TTHG");
	const vector<CoefficientHenleyGreenstein> coefficients = henyeyGreensteinLaw.getCoefficients();
	std::ostringstream aCoeffStream, g1CoeffStream, g2CoeffStream, absorptionStream, scatteringStream;
	for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
		aCoeffStream << coefficients[sb].getCoefficientA() << " ";
		g1CoeffStream << coefficients[sb].getCoefficientG1() << " ";
		g2CoeffStream << -coefficients[sb].getCoefficientG2() << " ";
		const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
		const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
		absorptionStream << (1.0 - albedo) * sigma << " ";
		scatteringStream << albedo * sigma << " ";
	}

	if (PhaseProperty::getPolarization()) {
		// 3 * numberOfSpectralBands are added to simulate Q, U, V
		// The optical properties are repeated in these bands
		for (unsigned int stokesCompoent = 0; stokesCompoent < 3; ++stokesCompoent) {
			for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
				aCoeffStream << coefficients[sb].getCoefficientA() << " ";
				g1CoeffStream << coefficients[sb].getCoefficientG1() << " ";
				g2CoeffStream << -coefficients[sb].getCoefficientG2() << " ";
				const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
				const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
				absorptionStream << (1.0 - albedo) * sigma << " ";
				scatteringStream << albedo * sigma << " ";
			}
		}
	}

	if (PhaseProperty::getFluorescence()) {
		// 2 * numberOfSpectralBands are added to simulate PSI and PSII
		// The optical properties are repeated in these bands
		for (unsigned int photoSystemIndex = 0; photoSystemIndex < 2; ++photoSystemIndex) {
			for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
				aCoeffStream << coefficients[sb].getCoefficientA() << " ";
				g1CoeffStream << coefficients[sb].getCoefficientG1() << " ";
				g2CoeffStream << -coefficients[sb].getCoefficientG2() << " ";
				const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
				const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
				absorptionStream << (1.0 - albedo) * sigma << " ";
				scatteringStream << albedo * sigma << " ";
			}
		}
	}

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
	std::ostringstream aCoeffStream, cCoeffStream, absorptionStream, scatteringStream;
	for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
		aCoeffStream << coefficients[sb].getCoefficientA() << " ";
		cCoeffStream << coefficients[sb].getCoefficientC() << " ";
		const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
		const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
		absorptionStream << (1.0 - albedo) * sigma << " ";
		scatteringStream << albedo * sigma << " ";
	}

	if (PhaseProperty::getPolarization()) {
		// 3 * numberOfSpectralBands are added to simulate Q, U, V
		// The optical properties are repeated in these bands
		for (unsigned int stokesCompoent = 0; stokesCompoent < 3; ++stokesCompoent) {
			for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
				aCoeffStream << coefficients[sb].getCoefficientA() << " ";
				cCoeffStream << coefficients[sb].getCoefficientC() << " ";
				const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
				const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
				absorptionStream << (1.0 - albedo) * sigma << " ";
				scatteringStream << albedo * sigma << " ";
			}
		}
	}

	if (PhaseProperty::getFluorescence()) {
		// 2 * numberOfSpectralBands are added to simulate PSI and PSII
		// The optical properties are repeated in these bands
		for (unsigned int photoSystemIndex = 0; photoSystemIndex < 2; ++photoSystemIndex) {
			for (unsigned int sb = 0; sb < genDTO.numberOfSpectralBands; sb++) {
				aCoeffStream << coefficients[sb].getCoefficientA() << " ";
				cCoeffStream << coefficients[sb].getCoefficientC() << " ";
				const double albedo = apf.getAlbedoForBand(sb) * apf.getAlbedoMultiplicativeFactorForBand(sb);
				const double sigma = apf.getSigmaForBand(sb) * apf.getSigmaMultiplicativeFactorForBand(sb);
				absorptionStream << (1.0 - albedo) * sigma << " ";
				scatteringStream << albedo * sigma << " ";
			}
		}
	}

	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "A", aCoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "C", cCoeffStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "multiscattering", "1");
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "absorption", absorptionStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "scattering", scatteringStream.str());
	genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol + "ior", "1");
}

void FluidMaterialWriter::writeLuxCoreMaterial(	PhaseGeneralParametersDTO & genDTO,
												const AirPhaseFunction & apf) const {
	std::ostringstream keyRootVol, keyRootMat;
	keyRootVol << "scene.op.volumes." << "fluid_" <<  apf.getIndex() << ".";
	const shared_ptr<AirLaw> airLaw = apf.getAirLaw();
		genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol.str() + "generator", "phase");
		if (airLaw->getType() == 0) {
			writeLuxCoreHenyeyGreensteinMaterial(genDTO, keyRootVol.str(), apf, *(std::dynamic_pointer_cast<AirHenleyGreenstein>(airLaw)));
		} else {
			writeLuxCoreRayleighMaterial(genDTO, keyRootVol.str(), apf, *(std::dynamic_pointer_cast<AirRayleigh>(airLaw)));
		}

		const phsdata::AirFunction * airFunction = apf.getPhsdata();
		if (airFunction != nullptr && airFunction->useMultiplicativeFactorForLUT && airFunction->nodeMultiplicativeFactor.is_initialized()) {
			const phsdata::MultiplicativeFactorList & mfl = *airFunction->nodeMultiplicativeFactor;
			bool useOpticalFactorMatrix = mfl.useSameOpticalFactorMatrixForAllBands && mfl.bandCommonOpticalFactors.is_initialized();
			if (!useOpticalFactorMatrix) {
				const unsigned int nbFactors = std::min<unsigned int>(genDTO.numberOfSpectralBands, mfl.factors.size());
				for (unsigned int sbi = 0; sbi < nbFactors && !useOpticalFactorMatrix; sbi++)
					useOpticalFactorMatrix = mfl.factors[sbi]->useOpticalFactorMatrix && mfl.factors[sbi]->opticalFactorMatrix.is_initialized();
			}
			if (useOpticalFactorMatrix) {
				const std::string textureName = "f" + std::to_string(apf.getIndex()) + "OF";
				const boost::filesystem::path outputDir = boost::filesystem::path(DartEnv::getCurrentSimulationOutputPath()) / PhaseUtils::getOutputFolder();
				if (_opticalFactorsWriter.writeTexture(genDTO, textureName, mfl, outputDir.string()))
					genDTO.luxCoreRenderSceneProperties.ajouterCle(keyRootVol.str() + "opticalFactors", textureName);
			}
		}
}

void FluidMaterialWriter::treat(PhaseGeneralParametersDTO & genDTO,
								AirPhaseFunction & apf) const {
	apf.readFileData(genDTO.lowerBandWavelength, genDTO.upperBandWavelength);
	writeLuxCoreMaterial(genDTO, apf);
}

} // namespace phase
