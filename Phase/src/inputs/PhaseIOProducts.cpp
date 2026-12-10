/*
 * PhaseIOProducts.cpp
 *
 *  v6 reader for products.xml (root node Products).
 */
#include "PhaseDAO.hpp"

void PhaseDAO::parseProducts(PhaseGeneralParametersDTO & genDTO) {
	DartSAParameters::openFile("products.xml");
	if (DartSAParameters::exists("Products"))
		genDTO._products.loadFromParameters("Products");
	DartSAParameters::terminate();
}
