/*
 * PhaseStructure.hpp
 *
 *  Created on: Apr 16, 2014
 *      Author: cajgfingert
 */

#ifndef PhaseStructure_HPP_
#define PhaseStructure_HPP_

typedef struct elem_tabspec // Tableau de gestion des directions speculaires
{
	int dir;
	double domegavp;
	double critere;
} elem_tabspec;

struct SpecularData {
	bool isSpecular;

	bool _useRefraction;

	int _specularRadianceDistribution;

	double refraction_index_down;
	double intensity_factor_up_to_down;
	double angular_divergence_up_to_down;
	double k_power_up_to_down;
	double refraction_index_up;
	double intensity_factor_down_to_up;
	double angular_divergence_down_to_up;
	double k_power_down_to_up;

	double albedo_down_to_up;
	double albedo_up_to_down;

	double albedo_refraction_down_to_up;
	double albedo_refraction_up_to_down;
};

struct TemperatureData {
	double directTransmittanceTemperature;
};

struct TemperatureFoliarData {
	double transmittanceTemperature;
};

struct SpecularFoliarData {
	bool _isSpecular;

	double roughnessTop;
	double roughnessBottom;
	double refractionIndexTop;
	double refractionIndexBottom;
	double roughnessCoefficientTop;
	double roughnessCoefficientBottom;
};

struct PropertyLambertian {
	double reflectance;
	double directTransmittance;
	double diffuseTransmittance;
};

struct PropertySpecular {
	double ni;
	double nt;
	double roughness;
	double tau; // optical depth
	double intensityR;
	double intensityT;
	int type; // 0 = interface; 1 = thin layer; 2 = glossy coating + diffuse base
	int baseBSDF;
	int baseBSDFIndex;

	SpecularData specularData;
	TemperatureData temperatureData;
};

struct PhaseExternProperty {

	double thetaView;
	double phiView;

	double thetaIncident;
	double phiIncident;

	double reflectance;
	double interpolatedReflectance;
};


struct PropertyHapke {
	double directTransmittance;
	double diffuseTransmittance;

	double hapkeParameterW;
	double hapkeParameterH1;
	double hapkeParameterH2;
	double hapkeParameterC1;
	double hapkeParameterC3;
	double hapkeParameterC2;
	double hapkeParameterC4;

	SpecularData specularData;
	TemperatureData temperatureData;
};

struct PropertyHapke2 {
	double directTransmittance;
	double diffuseTransmittance;

	double hapkeParameterW;
	double hapkeParameterC;
	double hapkeParameterB;
	double hapkeParameterH;
	double hapkeParameterB0;
	double hapkeParameterTh;

	SpecularData specularData;
	TemperatureData temperatureData;
};

struct PropertyRpv {
	double reflectance;

	double directTransmittance;
	double diffuseTransmittance;

//	double rpvParameterRho0;
	double rpvParameterK;
	double rpvParameterG;
	double rpvParameterH;
	double theta_max; // maximum theta larger than which the reflectance is saturated.

	SpecularData specularData;
	TemperatureData temperatureData;
};

struct FoliarProperty {
	double reflectanceTop;
	double reflectanceBottom;
	double transmittance;
	double bottomTransmittance;

	std::vector<double> topPSIBackward;
	std::vector<double> topPSIForward;
	std::vector<double> topPSIIBackward;
	std::vector<double> topPSIIForward;

	std::vector<double> bottomPSIBackward;
	std::vector<double> bottomPSIForward;
	std::vector<double> bottomPSIIBackward;
	std::vector<double> bottomPSIIForward;


	int typeOfLeafAngleDistribution;
	double foliarDimension;
	double averageLeafAngle;
	double ellipsePrincipalAngle;
	double ellipseEccentricity;
	double directTransmittance;
	double diffuseTransmittance;

	SpecularFoliarData specularFoliarData;
	TemperatureFoliarData temperatureData;
};

struct FTFoliar {
	int casPDF;
	bool ifSpecIntegration;
	bool ifDiffIntegration;
	int monteCarloCheck;
	unsigned int listDirectionsSize;
	unsigned int numDivDiff;
	unsigned int numDivSpecPol;
	double solidAnglesSum;
	int iterationStepPhi;
	int iterationStepTheta;
};

struct SolarIrradianceValues {
	double meanIrradianceBottomOfAtmosphere;
	double meanIrradianceTopOfAtmosphere;
	double meanSKYL;
	double temperatureAtmosphereAbsorption;
	std::vector<double> irradianceBottomOfAtmosphereVector;
	std::vector<double> irradianceTopOfAtmosphereVector;
	std::vector<double> irradianceForPonderationVector;
	std::vector<double> irradianceSpectralWavelengthVector;
	std::vector<double> temperatureAtmosphereAbsorptionVector;
	std::vector<double> skylVector;
	unsigned int numberOfIrradianceSpectralValues;
	unsigned int numberOfGasSpectralValue;
};

struct UserSpectralBand {
	double lowerLambdaValue;
	double upperLambdaValue;
//	std::string lowerLambdaString;
//	std::string upperLambdaString;
};

struct IrradianceSpectralBand {
	int lowerSpectralBandIdValue;
	int upperSpectralBandIdValue;

	std::string lowerSpectralBandIdString;
	std::string upperSpectralBandIdString;
};

struct AtmosphereAerosolParameters {
	int idLowerSpectralBand;
	int idUpperSpectralBand;
	std::string tableName;
	std::string columnsChoice;
	int nbColumnsChoice;
};

struct FluorescenceParameters {
	bool isFluorescent;
	std::string databaseName;
	std::string pythonScript; //"Fluspect_B_CX_P6.py" or "Fluspect_B_CX_PRO.py"
	double structureCoeff;
	double chlorophyll;
	double carotenoid;
	double brownPigment;
	double waterThickness;
	bool useNewCm;
	double leafMassPerArea;
	double Cbc;
	double Cp;
	double anthocyanin;
	double v2z;
	bool forceYield;
	bool useCombinedYields;
	double yieldPSI;
	double yieldPSII;

	bool useBioClimaticProfileEta;
	std::string bioClimaticFileRelativePath; // Currently generated by the SCOPE model
	int linkedOpticalPropertyType; // Phase function sharing the same profile/group
	int linkedOpticalPropertyIndex; // Phase function sharing the same profile/group
};

struct ProspectParameters {
	std::string inputProspectFile;
	std::string pythonScript; //"Fluspect_B_CX_P6.py" or "Fluspect_B_CX_PRO.py"
	double structureCoeff;
	double chlorophyll;
	double carotenoid;
	double brownPigment;
	double waterThickness;
	bool   useNewCm;
	double leafMassPerArea;
	double Cbc;
	double Cp;
	double anthocyanin;
	double v2z;
};


#endif
