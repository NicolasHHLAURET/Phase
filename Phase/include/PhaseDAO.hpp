/*! Time-stamp: <@(#) DART_PHASE_ReadPhaseParameters.hapkeParameterh   10/09/04 - 10:00:50   VBT MAGELLIUM>
 *********************************************************************
 *  @file    : DART_PHASE_ReadPhaseParameters.hapkeParameterh
 *
 *  Projet   : DART
 *
 *  Societe  : MAGELLIUM
 *
 *  Auteur   : VBT                               Date: 07/03/2005
 *
 *  Description : Contient les fonctions de lectures des fichiers d'entree xml.
 *
 *********************************************************************
 * Historique :
 *
 * V 4.4.0 27/06/2008  MAG-EMN : Surfaces translucides (livraison)
 * V 4.4.0 21/04/2008  MAG-EMN : Surfaces translucides (enrichissement des fonctions de lecture)
 * V 4.3.0 12/03/2007  MAG-EMN : Livraison
 * V 4.2.2 28/07/2006  CLF : Livraison
 * V 4.2.0 05/04/2006  CLF : Livraison
 * V 4.1.1 23/12/2005  CLF : Livraison
 * V 4.1.0 03/11/2005  VBT : Livraison
 * V 4.0.0 01/07/2005  VBT : Livraison
 * V 1.0  07/03/2005  VBT : First Revision
 *
 *********************************************************************
 * CVS $Log : DART_PHASE_ReadPhaseParameters.hapkeParameterh,v$
 */

#ifndef _PHASE_DAO
#define _PHASE_DAO

#include <vector>
#include <sstream>
#include <iostream>
#include <stdio.h>

#include "libDartBase.h"
#include "DartEnv.h"
#include "PhaseDTOs.hpp"
#include "PhaseProperty.hpp"
#include "containers/DirectionCartesienne.hpp"
#include "FichierProperties.hpp"
#include "./containers/air/AirPhaseFunction.hpp"
#include "GeneralDef.hpp"
#include "foliar/FoliarModel.hpp"
#include "containers/lights/LightsContainer.hpp"
#include "containers/lights/UnidirectionalLight.hpp"
#include "containers/lights/SpotLight.hpp"
#include "containers/lights/LightSphere.hpp"
#include "containers/TemperatureFunction.hpp"

/**
 *  @ingroup Phase
 *
 *  Fichier de lecture de fichier xml.
 */

/**
 * Verification de l'existance de l'ancien format de fichier
 *
 * @param char *File : contient le chemin complet vers le fichier a tester.
 *
 * @return 1 si le fichier existe
 */
//bool DART_PHASE_CheckOldPhaseParametersFile (string File) ;
class PhaseDAO {
private:

public:
	/**
	 * Permet de ne faire qu'une seule initialisation des fichiers pour ceux que l'on ouvre plusieurs fois.
	 */
	static void initPhase(bool fromStream = false);
	static void initXMLs(bool fromStream = false);

	/**
	 * Permet de ne faire qu'une seule fermeture des fichiers pour ceux que l'on ouvre plusieurs fois.
	 */
	static void closePhase();


	static void readMaterials(PhaseGeneralParametersDTO & genDTO);

	static bool readPhaseParameters(PhaseGeneralParametersDTO & genDTO);


	static void parseSpectralBands(PhaseGeneralParametersDTO & genDTO);
	static void loadSpectralBands(PhaseGeneralParametersDTO & genDTO);
	static void parseSceneGeometry(PhaseGeneralParametersDTO & genDTO);
	static void parseAtmosphere(PhaseGeneralParametersDTO & genDTO);
	static void parseProducts(PhaseGeneralParametersDTO & genDTO);
	static void parseSettings(PhaseGeneralParametersDTO & genDTO);


	static void parseSources(PhaseGeneralParametersDTO & genDTO);

	static bool readIrradianceParameters(	PhaseGeneralParametersDTO & genDTO,
											std::vector<double> & irradiance,
											std::vector<double> & skyl);













	/*
	 * read parameters of specular scatteirng function
	 * */






	// Mixed optical properties









	static bool readAndStoreDirections(PhaseGeneralParametersDTO & genDTO);

	static bool readSecondarySourcesOfLight(PhaseGeneralParametersDTO & genDTO, LightsContainer & lightsContainer);



	static void readTOABOAFromFile(	const std::string & preGeneratedBoaFile, unsigned int & numberOfSpectralBands);

	static void readOverrideBandRadianceFile(const std::string & overrideFileParameter, vector<vector<double> > & overrideBandRadianceFileContent);

	static bool skipBOM(std::istream & in);
	static bool readPlotTxt(const std::string & fileName,
							PhaseGeneralParametersDTO & genDTO);

private:
	static void parseOpticalMaterials(PhaseGeneralParametersDTO & genDTO);
	static void validateMaterialIndices(PhaseGeneralParametersDTO & genDTO);
	static void parseEmissionMaterials(PhaseGeneralParametersDTO & genDTO);
	static phsdata::DirectEmission parseDirectEmission(const string & header, int idx);
	static phsdata::IlluminationRatio parseIlluminationRatio(const string & header, int idx);
	static phsdata::EmissionMatrix parseEmissionMatrix(const string & header, int idx);
	static phsdata::EmissionPerTriangle parseEmissionPerTriangle(const string & header, int idx);
};

#endif
