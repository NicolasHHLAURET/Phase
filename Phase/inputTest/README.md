# Input/Output Test folder
This folder reproduces a typical DART simulation structure.
the phase executable expects an environment variable 'DART_LOCAL' pointing
to the folder containing this file

To run a simulation, 2 environmment variables have to be set (see DartEnv::getHomePath() and DartEnv::getLocalHomePath(), in libDartEnv/src/DartEnv.cpp):
Both DART_HOME and DART_LOCAL have to direct toward Phase/inputTest

The program takes as argument "-path _simulationName_" (see main() in Phase/src/Phase.cpp)
_simulationName_ is the relative folder path of a test simulation in the simulations folder.
For example:
phase.exe -path XMLv6/Materials
will run the v6 Materials simulation

v5 simulations are not designed to be run.
