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

#include <boost/optional.hpp>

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
		if (weightReflectanceParameters && DartSAParameters::getNbOf(prefix + ".WeightingParameters") > 0)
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
		if (DartSAParameters::getNbOf(prefix + ".IrradianceDatabaseNode") > 0)
			irradianceDatabaseNode.loadFromParameters(prefix + ".IrradianceDatabaseNode");
		if (DartSAParameters::getNbOf(prefix + ".BandIrradianceFileNode") > 0)
			bandIrradianceFile = DartSAParameters::get<std::string>(prefix + ".BandIrradianceFileNode.bandIrradianceFile");
		if (DartSAParameters::getNbOf(prefix + ".Illumination") > 0)
			illuminationFileName = DartSAParameters::get<std::string>(prefix + ".Illumination.illuminationFileName");
		if (DartSAParameters::getNbOf(prefix + ".FtiImportation") > 0) {
			hasFtiFile = true;
			ftiFileName = DartSAParameters::get<std::string>(prefix + ".FtiImportation.ftiFileName");
		}
		if (DartSAParameters::getNbOf(prefix + ".SpectralIrradiance") > 0) {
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
	unsigned int indexTypeLink = 0;
	NodeIlluminationMode nodeIlluminationMode;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::exists(prefix + ".indexTypeLink"))
			indexTypeLink = DartSAParameters::get<unsigned int>(prefix + ".indexTypeLink");
		if (DartSAParameters::getNbOf(prefix + ".NodeIlluminationMode") > 0)
			nodeIlluminationMode.loadFromParameters(prefix + ".NodeIlluminationMode");
	}
};

class CarthesianDirection {
public:
	double directionX = 0.0;
	double directionY = 0.0;
	double directionZ = 0.0;

	void loadFromParameters(const std::string & prefix) {
		directionX = DartSAParameters::get<double>(prefix + ".directionX");
		directionY = DartSAParameters::get<double>(prefix + ".directionY");
		directionZ = DartSAParameters::get<double>(prefix + ".directionZ");
	}
};

class SphericalDirection {
public:
	double directionTheta = 0.0;
	double directionPhi = 0.0;

	void loadFromParameters(const std::string & prefix) {
		directionTheta = DartSAParameters::get<double>(prefix + ".directionTheta");
		directionPhi = DartSAParameters::get<double>(prefix + ".directionPhi");
	}
};

class EulerAngles {
public:
	unsigned int angleDefinition = 0;
	double angle1 = 0.0;
	double angle2 = 0.0;
	double angle3 = 0.0;

	void loadFromParameters(const std::string & prefix) {
		angleDefinition = DartSAParameters::get<unsigned int>(prefix + ".angleDefinition");
		angle1 = DartSAParameters::get<double>(prefix + ".angle1");
		angle2 = DartSAParameters::get<double>(prefix + ".angle2");
		angle3 = DartSAParameters::get<double>(prefix + ".angle3");
	}
};

class InfiniteUnidirectionalIlluminationSource {
public:
	unsigned int directionDefinition = 0;
	unsigned int frameDefinition = 0;
	boost::optional<CarthesianDirection> carthesianDirection;
	boost::optional<SphericalDirection> sphericalDirection;
	boost::optional<EulerAngles> eulerAngles;

	void loadFromParameters(const std::string & prefix) {
		directionDefinition = DartSAParameters::get<unsigned int>(prefix + ".directionDefinition");
		frameDefinition = DartSAParameters::get<unsigned int>(prefix + ".frameDefinition");
		if (DartSAParameters::getNbOf(prefix + ".CarthesianDirection") > 0) {
			carthesianDirection = CarthesianDirection();
			carthesianDirection->loadFromParameters(prefix + ".CarthesianDirection");
		}
		if (DartSAParameters::getNbOf(prefix + ".SphericalDirection") > 0) {
			sphericalDirection = SphericalDirection();
			sphericalDirection->loadFromParameters(prefix + ".SphericalDirection");
		}
		if (DartSAParameters::getNbOf(prefix + ".EulerAngles") > 0) {
			eulerAngles = EulerAngles();
			eulerAngles->loadFromParameters(prefix + ".EulerAngles");
		}
	}
};

class SphereDirection {
public:
	unsigned int directionDefinition = 0;
	double secondarySourceZenithAngle = 0.0;
	double secondarySourceAzimuthAngle = 0.0;
	double distance = 0.0;

	void loadFromParameters(const std::string & prefix) {
		directionDefinition = DartSAParameters::get<unsigned int>(prefix + ".directionDefinition");
		secondarySourceZenithAngle = DartSAParameters::get<double>(prefix + ".secondarySourceZenithAngle");
		secondarySourceAzimuthAngle = DartSAParameters::get<double>(prefix + ".secondarySourceAzimuthAngle");
		distance = DartSAParameters::get<double>(prefix + ".distance");
	}
};

class SphereIlluminationSourcePosition {
public:
	double secondarySourcePositionX = 0.0;
	double secondarySourcePositionY = 0.0;
	double secondarySourcePositionZ = 0.0;

	void loadFromParameters(const std::string & prefix) {
		secondarySourcePositionX = DartSAParameters::get<double>(prefix + ".secondarySourcePositionX");
		secondarySourcePositionY = DartSAParameters::get<double>(prefix + ".secondarySourcePositionY");
		secondarySourcePositionZ = DartSAParameters::get<double>(prefix + ".secondarySourcePositionZ");
	}
};

class SphereIlluminationSource {
public:
	double sphereRadius = 0.0;
	unsigned int sampling = 0;
	unsigned int positionDefinition = 0;
	boost::optional<SphereDirection> sphereDirection;
	boost::optional<SphereIlluminationSourcePosition> sphereIlluminationSourcePosition;

	void loadFromParameters(const std::string & prefix) {
		sphereRadius = DartSAParameters::get<double>(prefix + ".sphereRadius");
		sampling = DartSAParameters::get<unsigned int>(prefix + ".sampling");
		positionDefinition = DartSAParameters::get<unsigned int>(prefix + ".positionDefinition");
		if (DartSAParameters::getNbOf(prefix + ".SphereDirection") > 0) {
			sphereDirection = SphereDirection();
			sphereDirection->loadFromParameters(prefix + ".SphereDirection");
		}
		if (DartSAParameters::getNbOf(prefix + ".SphereIlluminationSourcePosition") > 0) {
			sphereIlluminationSourcePosition = SphereIlluminationSourcePosition();
			sphereIlluminationSourcePosition->loadFromParameters(prefix + ".SphereIlluminationSourcePosition");
		}
	}
};

class SpotPosition {
public:
	double secondarySourcePositionX = 0.0;
	double secondarySourcePositionY = 0.0;
	double secondarySourcePositionZ = 0.0;

	void loadFromParameters(const std::string & prefix) {
		secondarySourcePositionX = DartSAParameters::get<double>(prefix + ".secondarySourcePositionX");
		secondarySourcePositionY = DartSAParameters::get<double>(prefix + ".secondarySourcePositionY");
		secondarySourcePositionZ = DartSAParameters::get<double>(prefix + ".secondarySourcePositionZ");
	}
};

class SpotIlluminationSource {
public:
	double fov = 0.0;
	unsigned int directionDefinition = 0;
	unsigned int frameDefinition = 0;
	boost::optional<SpotPosition> spotPosition;
	boost::optional<CarthesianDirection> carthesianDirection;
	boost::optional<SphericalDirection> sphericalDirection;
	boost::optional<EulerAngles> eulerAngles;

	void loadFromParameters(const std::string & prefix) {
		fov = DartSAParameters::get<double>(prefix + ".fov");
		directionDefinition = DartSAParameters::get<unsigned int>(prefix + ".directionDefinition");
		frameDefinition = DartSAParameters::get<unsigned int>(prefix + ".frameDefinition");
		if (DartSAParameters::getNbOf(prefix + ".SpotPosition") > 0) {
			spotPosition = SpotPosition();
			spotPosition->loadFromParameters(prefix + ".SpotPosition");
		}
		if (DartSAParameters::getNbOf(prefix + ".CarthesianDirection") > 0) {
			carthesianDirection = CarthesianDirection();
			carthesianDirection->loadFromParameters(prefix + ".CarthesianDirection");
		}
		if (DartSAParameters::getNbOf(prefix + ".SphericalDirection") > 0) {
			sphericalDirection = SphericalDirection();
			sphericalDirection->loadFromParameters(prefix + ".SphericalDirection");
		}
		if (DartSAParameters::getNbOf(prefix + ".EulerAngles") > 0) {
			eulerAngles = EulerAngles();
			eulerAngles->loadFromParameters(prefix + ".EulerAngles");
		}
	}
};

class SecondaryIrradianceDatabaseNode {
public:
	std::string databaseName;
	std::string irradianceTable;
	std::string irradianceColumn;

	void loadFromParameters(const std::string & prefix) {
		databaseName = DartSAParameters::get<std::string>(prefix + ".databaseName");
		irradianceTable = DartSAParameters::get<std::string>(prefix + ".irradianceTable");
		irradianceColumn = DartSAParameters::get<std::string>(prefix + ".irradianceColumn");
	}
};

class SecondarySpectralIrradianceValue {
public:
	double irradiance = 0.0;
	double skyl = 0.0;

	void loadFromParameters(const std::string & prefix) {
		irradiance = DartSAParameters::get<double>(prefix + ".irradiance");
		if (DartSAParameters::exists(prefix + ".skyl"))
			skyl = DartSAParameters::get<double>(prefix + ".skyl");
	}
};

class SecondarySpectralIrradiance {
public:
	int irraDef = 0;
	std::vector<SecondarySpectralIrradianceValue> values;

	void loadFromParameters(const std::string & prefix) {
		irraDef = DartSAParameters::get<int>(prefix + ".irraDef");
		int count = DartSAParameters::getNbOf(prefix + ".SecondarySpectralIrradianceValue");
		for (int i = 0; i < count; ++i) {
			SecondarySpectralIrradianceValue value;
			value.loadFromParameters(prefix + ".SecondarySpectralIrradianceValue[" + std::to_string(i) + "]");
			values.push_back(value);
		}
	}
};

class SecondaryIlluminationSource {
public:
	unsigned int type = 0;
	unsigned int irradianceMode = 0;
	unsigned int indexTypeLink = 0;
	boost::optional<InfiniteUnidirectionalIlluminationSource> infiniteUnidirectionalIlluminationSource;
	boost::optional<SphereIlluminationSource> sphereIlluminationSource;
	boost::optional<SpotIlluminationSource> spotIlluminationSource;
	boost::optional<SecondaryIrradianceDatabaseNode> secondaryIrradianceDatabaseNode;
	boost::optional<std::string> bandIrradianceFile;
	boost::optional<SecondarySpectralIrradiance> secondarySpectralIrradiance;

	void loadFromParameters(const std::string & prefix) {
		type = DartSAParameters::get<unsigned int>(prefix + ".type");
		irradianceMode = DartSAParameters::get<unsigned int>(prefix + ".irradianceMode");
		if (DartSAParameters::exists(prefix + ".indexTypeLink"))
			indexTypeLink = DartSAParameters::get<unsigned int>(prefix + ".indexTypeLink");
		if (DartSAParameters::getNbOf(prefix + ".InfiniteUnidirectionalIlluminationSource") > 0) {
			infiniteUnidirectionalIlluminationSource = InfiniteUnidirectionalIlluminationSource();
			infiniteUnidirectionalIlluminationSource->loadFromParameters(prefix + ".InfiniteUnidirectionalIlluminationSource");
		}
		if (DartSAParameters::getNbOf(prefix + ".SphereIlluminationSource") > 0) {
			sphereIlluminationSource = SphereIlluminationSource();
			sphereIlluminationSource->loadFromParameters(prefix + ".SphereIlluminationSource");
		}
		if (DartSAParameters::getNbOf(prefix + ".SpotIlluminationSource") > 0) {
			spotIlluminationSource = SpotIlluminationSource();
			spotIlluminationSource->loadFromParameters(prefix + ".SpotIlluminationSource");
		}
		if (DartSAParameters::getNbOf(prefix + ".SecondaryIrradianceDatabaseNode") > 0) {
			secondaryIrradianceDatabaseNode = SecondaryIrradianceDatabaseNode();
			secondaryIrradianceDatabaseNode->loadFromParameters(prefix + ".SecondaryIrradianceDatabaseNode");
		}
		if (DartSAParameters::getNbOf(prefix + ".BandIrradianceFileNode") > 0)
			bandIrradianceFile = DartSAParameters::get<std::string>(prefix + ".BandIrradianceFileNode.bandIrradianceFile");
		if (DartSAParameters::getNbOf(prefix + ".SecondarySpectralIrradiance") > 0) {
			secondarySpectralIrradiance = SecondarySpectralIrradiance();
			secondarySpectralIrradiance->loadFromParameters(prefix + ".SecondarySpectralIrradiance");
		}
	}
};

class Sources {
public:
	PrimaryIlluminationSource primaryIlluminationSource;
	std::vector<SecondaryIlluminationSource> secondaryIlluminationSources;

	void loadFromParameters(const std::string & prefix) {
		if (DartSAParameters::getNbOf(prefix + ".PrimaryIlluminationSource") > 0)
			primaryIlluminationSource.loadFromParameters(prefix + ".PrimaryIlluminationSource");
		int count = DartSAParameters::getNbOf(prefix + ".SecondaryIlluminationSource");
		for (int i = 0; i < count; ++i) {
			SecondaryIlluminationSource source;
			source.loadFromParameters(prefix + ".SecondaryIlluminationSource[" + std::to_string(i) + "]");
			secondaryIlluminationSources.push_back(source);
		}
	}
};

}

#endif /* INCLUDE_INPUTS_STORAGE_SOURCES_HPP_ */
