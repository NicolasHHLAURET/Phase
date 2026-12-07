/*
 * Sources.hpp
 *
 *  Illumination-mode storage for the v6 format: Sources.PrimaryIlluminationSource
 *  of sources.xml (see XMLTemplate v6). Only the NodeIlluminationMode subtree
 *  used by the irradiance loading is modeled for now; the sun definition and
 *  secondary sources are read by their own future readers.
 */

#ifndef INCLUDE_INPUTS_STORAGE_SOURCES_HPP_
#define INCLUDE_INPUTS_STORAGE_SOURCES_HPP_

#include <string>
#include <vector>

#include "DartSAParameters.h"

namespace phsdata {

class IrradianceDatabaseNode {
public:
	std::string databaseName;
	std::string irradianceTable;
	std::string irradianceColumn;
	bool weightAtmosphereParameters = true;
	bool weightReflectanceParameters = true;
	double sceneAverageTemperatureForPonderation = 300.0;

	void loadFromParameters(const std::string & prefix) {
		databaseName = DartSAParameters::get<std::string>(prefix + ".databaseName");
		irradianceTable = DartSAParameters::get<std::string>(prefix + ".irradianceTable");
		irradianceColumn = DartSAParameters::get<std::string>(prefix + ".irradianceColumn");
		weightAtmosphereParameters = DartSAParameters::get<bool>(prefix + ".weightAtmosphereParameters");
		weightReflectanceParameters = DartSAParameters::get<bool>(prefix + ".weightReflectanceParameters");
		if (weightReflectanceParameters && DartSAParameters::exists(prefix + ".WeightingParameters"))
			sceneAverageTemperatureForPonderation = DartSAParameters::get<double>(prefix + ".WeightingParameters.sceneAverageTemperatureForPonderation");
	}
};

class SpectralIrradianceValue {
public:
	unsigned int bandNumber = 0;
	double irradiance = 0.0;
	double skyl = 0.0;

	void loadFromParameters(const std::string & prefix) {
		bandNumber = DartSAParameters::get<unsigned int>(prefix + ".bandNumber");
		irradiance = DartSAParameters::get<double>(prefix + ".irradiance");
		if (DartSAParameters::exists(prefix + ".skyl"))
			skyl = DartSAParameters::get<double>(prefix + ".skyl");
	}
};

class NodeIlluminationMode {
public:
	int irradianceMode = 0;

	IrradianceDatabaseNode irradianceDatabaseNode; // irradianceMode == 0
	std::string bandIrradianceFile; // irradianceMode == 3
	std::string illuminationFileName; // irradianceMode == 2
	bool hasFtiFile = false;
	std::string ftiFileName; // irradianceMode == 2 and Atmosphere.transfer_TOAtoBOA == 2
	int irraDef = 0; // irradianceMode == 1
	std::vector<SpectralIrradianceValue> spectralIrradianceValues; // irradianceMode == 1

	void loadFromParameters(const std::string & prefix) {
		irradianceMode = DartSAParameters::get<int>(prefix + ".irradianceMode");
		if (DartSAParameters::exists(prefix + ".IrradianceDatabaseNode"))
			irradianceDatabaseNode.loadFromParameters(prefix + ".IrradianceDatabaseNode");
		if (DartSAParameters::exists(prefix + ".BandIrradianceFileNode"))
			bandIrradianceFile = DartSAParameters::get<std::string>(prefix + ".BandIrradianceFileNode.bandIrradianceFile");
		if (DartSAParameters::exists(prefix + ".Illumination"))
			illuminationFileName = DartSAParameters::get<std::string>(prefix + ".Illumination.illuminationFileName");
		if (DartSAParameters::exists(prefix + ".FtiImportation")) {
			hasFtiFile = true;
			ftiFileName = DartSAParameters::get<std::string>(prefix + ".FtiImportation.ftiFileName");
		}
		if (DartSAParameters::exists(prefix + ".SpectralIrradiance")) {
			const std::string spectralPrefix = prefix + ".SpectralIrradiance";
			irraDef = DartSAParameters::get<int>(spectralPrefix + ".irraDef");
			int count = DartSAParameters::getNbOf(spectralPrefix + ".SpectralIrradianceValue");
			for (int i = 0; i < count; ++i) {
				SpectralIrradianceValue value;
				value.loadFromParameters(spectralPrefix + ".SpectralIrradianceValue[" + std::to_string(i) + "]");
				spectralIrradianceValues.push_back(value);
			}
		}
	}
};

class PrimaryIlluminationSource {
public:
	NodeIlluminationMode nodeIlluminationMode;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".NodeIlluminationMode"))
			nodeIlluminationMode.loadFromParameters(prefix + ".NodeIlluminationMode");
	}
};

class Sources {
public:
	PrimaryIlluminationSource primaryIlluminationSource;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".PrimaryIlluminationSource"))
			primaryIlluminationSource.loadFromParameters(prefix + ".PrimaryIlluminationSource");
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_SOURCES_HPP_ */
