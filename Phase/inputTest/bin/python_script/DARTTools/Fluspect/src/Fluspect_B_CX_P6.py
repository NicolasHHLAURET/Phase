#!/usr/bin/env python
# -*-coding: utf8 -*-
##################################################################################################################################################
#  The function calculates reflectance and transmittance spectra of a leaf using FLUSPECT and four excitation-fluorescence matrices
# as designed by: Wout Verhoef, Christiaan van der Tol (tol@itc.nl), Joris Timmermans (version FLUSPECT_B_CX, January 2015). 
# 
# Inclusion of Anthocyanin pigments according to PROSPECT 6 (D) of Jean-Baptiste F?ret (jean-baptiste.feret@teledetection.fr)
# was implemented by Zbynek Malenovsky (zbynek.malenovsky@gmail.com) and Ghania Medjdoub (version FLUSPECT_B_CX_P6, January 2015).
#
# usage:
# [leafopt] = fluspect_B_CX_P6(spectral,leafbio,opticalParameters)
# 
# inputs:
# Cab         = leafbio['Cab']    # Chlorophyll content [ug cm^-2]
# Cca         = leafbio['Cca']    # Carotenoid content [ug cm^-2]
# V2Z         = leafbio['V2Z']    # Violaxanthin - Zeaxanthin transition status [0-1]
# Can         = leafbio['Can']    # Anthocyanin content [ug cm^-2]; Anthocyanins are not simulated if Can = 0                               
# Cw          = leafbio['Cw']     # Water column [cm]
# Cdm         = leafbio['Cdm']    # Dry matter content [g cm^-2]
# Cs          = leafbio['Cs']     # Fraction of senescent matter [0-1]
# N           = leafbio['N']      # Messophyl structural parameter [1.0-3.5]
# fqe         = leafbio['fqe']    # Chl. fluorescence quantum yield of PSI (first) & PSII (second);
#                                 # Chl. fluorescence is not simulated if fqe = 0
# nr          = opticalParameters['nr']     # defractive index
# Kdm         = opticalParameters['Kdm']    # specific absorption coefficent of dry matter
# Kab         = opticalParameters['Kab']    # specific absorption coefficent of Chl. a+b
# Kca         = opticalParameters['Kca']    # specific absorption coefficent of Car. x+c
# KcaV        = opticalParameters['KcaV']   # specific absorption coefficent of Violaxanthin 
# KcaZ        = opticalParameters['KcaZ']   # specific absorption coefficent of Zeaxanthin
# Kan         = opticalParameters['Kan']    # specific absorption coefficent of Anthocyanins
# Kw          = opticalParameters['Kw']     # specific absorption coefficent of water
# Ks          = opticalParameters['Ks']     # specific absorption coefficent of scenescent matter
# phiI        = opticalParameters['phiI']   # distribution of PSI chl. fluorescence
# phiII       = opticalParameters['phiII']  # distribution of PSII chl. fluorescence
#
# outputs:
# refl	      = leafopt['refl']  # reflectance
# tran        = leafopt['trans'] # transmittance
# MbI and MbII  		 # backward scattering fluorescence matrix I for PSI and II for PSII
# MfI and MfII  		 # forward scattering fluorescence matrix I for PSI and II for PSII
##################################################################################################################################################
from __future__ import with_statement
from __future__ import division
import numpy as np
# import matplotlib
import matplotlib.pyplot as plt
# import scipy.integrate as si
# from scipy.integrate import quad
from mpmath import *
# import math
# from math import *
# import cmath
import cProfile
import argparse
#import multiprocessing as mp

##################################################################################################################################################	
### FLUSPECT/PROSPECT MODEL FUNCTION ###
##################################################################################################################################################	
#def  fluspect_B_CX_P6(spectral, leafbio, opticalParameters, q):
def  fluspect_B_CX_P6(spectral, leafbio, opticalParameters):
	# fixed parameter for the fluorescence module
	ndub = 15  # number of doublings applied

	if leafbio['V2Z'] == -999:
		# Use old Kca spectrum if this is given as input
		Kca = opticalParameters['Kca']         
	else:
		# Otherwise make linear combination based on V2Z
		# For V2Z going from 0 to 1 we go from Viola to Zea
		Kca = (1 - leafbio['V2Z']) * opticalParameters['KcaV'] + leafbio['V2Z'] * opticalParameters['KcaZ']    

	# # PROSPECT calculations
	# Computation of a Fluspect compact leaf layer absorption extended by Anthocyanins (Can*Kan) as in PROSPECT 6
	Kall = (leafbio['Cab'] * opticalParameters['Kab'] + leafbio['Cca'] * Kca + leafbio['Can'] * opticalParameters['Kan'] + leafbio['Cdm'] * opticalParameters['Kdm'] + leafbio['Cw'] * opticalParameters['Kw'] + leafbio['Cs'] * opticalParameters['Ks']) / leafbio['N']         
	
	j = (Kall > 0).nonzero()  # Non-conservative scattering (normal case)
	t1 = (np.ones(len(Kall)) - Kall) * np.exp(-Kall)
	temp = []
	for ii in range(len(Kall)):
		temp.append(float(expint(1, Kall[ii])))
		
	t2 = Kall ** 2 * temp
	tau = np.ones(len(Kall))
	tau[j] = t1[j] + t2[j]                   
	kChlrel = np.zeros(len(t1))
	kChlrel[j] = leafbio['Cab'] * opticalParameters['Kab'][j] / (Kall[j] * leafbio['N'])        
	
	# # Reflectance and transmittance at the interface:
	## -------------------------------------------------------------------------
	# # Allen W.A., Gausman H.W., Richardson A.J., Thomas J.R. (1969),
	# # Interaction of isotropic ligth with a compact plant leaf, J. Opt.
	# # Soc. Am., 59(10):1376-1379.
	## -------------------------------------------------------------------------
	# # Cone incidence angle was changed from 59 to 40 (PROSPECT 6) in accordance 
	# # with leaf surface-light interacption experiments: 
	## -------------------------------------------------------------------------
	# # Bousquet L., Lacherade S., Jacquemoud S., Moya I. (2005), Leaf BRDF 
	# # measurements and model for specular and diffuse components
	# # differentiation, Rem. Sen. of Environ., 98: 201-211.
	## -------------------------------------------------------------------------

	talf = calctav(40, opticalParameters['nr'])                      
	ralf = np.ones(len(talf)) - talf	
	t12 = calctav(90, opticalParameters['nr'])
	r12 = np.ones(len(t12)) - t12
	t21 = t12 / (opticalParameters['nr'] ** 2)
	r21 = np.ones(len(t12)) - t21

	# top surface side

	denom = np.ones(len(r21)) - r21 * r21 * tau * tau
	Ta = talf * tau * t21 / denom
	Ra = ralf + r21 * tau * Ta

	# bottom surface side

	t = t12 * tau * t21 / denom
	r = r12 + r21 * tau * t
	
	# Reflectance and transmittance of N layers
	# Stokes equations to compute properties of next N-1 layers (N real)
	# Normal case:
	# -------------------------------------------------------------------------
	# Stokes G.G. (1862), On the intensity of the light reflected from
	# or transmitted through a pile of plates, Proc. Roy. Soc. Lond.,
	# 11:545-556.
	# -------------------------------------------------------------------------

	D = np.sqrt((np.ones(len(r)) + r + t) * (np.ones(len(r)) + r - t) * (np.ones(len(r)) - r + t) * (np.ones(len(r)) - r - t))		
	rq = r ** 2
	tq = t ** 2
	a = (np.ones(len(r)) + rq - tq + D) / (2 * r)
	b = (np.ones(len(r)) - rq + tq + D) / (2 * t)

	bNm1 = b ** (leafbio['N'] - 1)
	bN2 = bNm1 * bNm1
	a2 = a ** 2
	denom = a2 * bN2 - np.ones(len(a2))
	Rsub = a * (bN2 - np.ones(len(bN2))) / denom
	Tsub = bNm1 * (a2 - np.ones(len(a2))) / denom
	
	# case of zero absorption

	j = ((r + t) >= 1).nonzero()		
	Tsub[j] = t[j] / (t[j] + (np.ones(len(j)) - t[j]) * (leafbio['N'] - 1))	
	Rsub[j] = np.ones(len(j)) - Tsub[j]
	
	# Reflectance and transmittance of the leaf: combine top layer with next N-1 layers

	denom = np.ones(len(r)) - Rsub * r
	tran = Ta * Tsub / denom
	refl = Ra + Ta * Rsub * t / denom

	leafopt = dict()
	leafopt["refl"] = refl
	leafopt["tran"] = tran
	leafopt["kChlrel"] = kChlrel

	# From here a new path is taken: The doubling method used to calculate
	# fluoresence is now only applied to the part of the leaf where absorption
	# takes place, that is, the part exclusive of the leaf-air interfaces. The
	# reflectance (rho) and transmittance (tau) of this part of the leaf are
	# now determined by "subtracting" the interfaces

	Rb = (refl - ralf) / (talf * t21 + (refl - ralf) * r21)  # Remove the top interface
	Z = tran * (np.ones(len(r21)) - Rb * r21) / (talf * t21)  # Derive Z from the transmittance

	rho = (Rb - r21 * Z ** 2) / (np.ones(len(r)) - (r21 * Z) ** 2)  # Reflectance and transmittance
	tau = (np.ones(len(r)) - Rb * r21) / (np.ones(len(r)) - (r21 * Z) ** 2) * Z  # of the mesophyll layer
	t = tau	
	zero = np.zeros(len(rho))
	r = np.maximum.reduce([rho, zero])  # Avoid negative r

	# Derive Kubelka-Munk s and k

	I_rt = ((r + t) < 1)
	I_rt2 = np.where((r + t) < 1)			
	
	D[I_rt] = np.sqrt((1 + r[I_rt] + t[I_rt]) * (1 + r[I_rt] - t[I_rt]) * (1 - r[I_rt] + t[I_rt]) * (1 - r[I_rt] - t[I_rt]))		
	with np.errstate(divide='ignore'):
		a[I_rt] = (np.ones(len(a[I_rt])) + r[I_rt] ** 2 - t[I_rt] ** 2 + D[I_rt]) / (2 * r[I_rt])
	b[I_rt] = (np.ones(len(b[I_rt])) - r[I_rt] ** 2 + t[I_rt] ** 2 + D[I_rt]) / (2 * t[I_rt])

	a[np.where(I_rt != True)] = 1
	b[np.where(I_rt != True)] = 1			

	s = r / t
	I_a = np.where(np.logical_and(a > 1 , a != np.Inf))	
	s[I_a] = (2 * a[I_a]) / ((a[I_a] ** 2 - np.ones(len(I_a)))) * np.log(b[I_a])

	k = np.log(b)														
	k [I_a] = (a[I_a] - np.ones(len(I_a))) / (a[I_a] + np.ones(len(I_a))) * np.log(b[I_a])			
	kChl = kChlrel * k

	# # Fluorescence of the leaf mesophyll layer
	# Fluorescence part is skipped for fqe = 0
	if len(leafbio['fqe']) == len(np.where(leafbio['fqe'] > 0.0)[0]):

		wle = spectral['wlE'].transpose()  # excitation wavelengths, transpose to column
		wlf = spectral['wlF'].transpose()  # fluorescnece wavelengths, transpose to column
		wlp = spectral['wlP']  # PROSPECT wavelengths, kept as a row vector

		minwle = wle.min(0)          
		maxwle = wle.max(0)
		minwlf = wlf.min(0)
		maxwlf = wlf.max(0)
		
		# indices of wle and wlf within wlp

		Iwle = np.where(np.logical_and(wlp >= minwle , wlp <= maxwle))		
		Iwlf = np.where(np.logical_and(wlp >= minwlf , wlp <= maxwlf))		
		eps = 2 ** (-ndub)

		# initialisations

		te = 1 - (k[Iwle] + s[Iwle]) * eps
		tf = 1 - (k[Iwlf] + s[Iwlf]) * eps  
		re = s[Iwle] * eps
		rf = s[Iwlf] * eps

		v1 = (np.exp(-wlf / 10))
		v2 = (np.exp(wle.transpose() / 10))
		v1multv2 = [ii * jj for ii in v1 for jj in v2]
		matrix = np.reshape(v1multv2, [len(v1), len(v2)])
		sigmoid = 1 / ((1 + matrix))  # matrix computed as an outproduct

		# Other factor .5 deleted, since these are the complete efficiencies
		# for either PSI or PSII, not a linear combination		

		u1 = ((0.5 * opticalParameters['phiI'][Iwlf]) * eps)
		u2 = kChl[Iwle].transpose()		
		u3 = ((0.5 * opticalParameters['phiII'][Iwlf]) * eps)
	
		u1multu2 = [iii * jjj for iii in u1 for jjj in u2]
		matrix2 = np.reshape(u1multu2, [len(u1), len(u2)])
		mfi1 = matrix2 * sigmoid
		u3multu2 = [w * b for w in u3 for b in u2]
		matrix3 = np.reshape(u3multu2, [len(u3), len(u2)])
		mfii1 = matrix3 * sigmoid

		MfI = leafbio['fqe'][0] * mfi1
		MbI = leafbio['fqe'][0] * mfi1
		MfII = leafbio['fqe'][1] * mfii1
		MbII = leafbio['fqe'][1] * mfii1

		Ih = ones(te.size)  # row of ones
		Iv = ones(tf.size)  # columns of ones  

		# Doubling routine
		for i in range (1, ndub + 1):
			xe = te / (1 - re * re)  			
			ten = te * xe 
			ren = re * (1 + ten) 
			xf = tf / (np.ones(len(rf)) - rf * rf) 
			tfn = tf * xf  
			rfn = rf * (1 + tfn)

			matrix3 = np.array([xf, ] * len(Ih)).transpose()
			matrix4 = np.array([xe, ] * len(Iv))

			A11 = matrix3 + matrix4
			
			xfmultxe_prime = [ww * bb for ww in xf for bb in (xe.transpose())]
			matrix5 = np.reshape(xfmultxe_prime, [len(xf), len(xe.transpose())])

			matrix6 = np.array([rf, ] * len(Ih)).transpose()			
			matrix7 = np.array([re, ] * len(Iv))

			A12 = matrix5 * (matrix6 + matrix7)
			
			rfmultre_prime = [g * h for g in rf for h in (re.transpose())]
			matr1 = np.reshape(rfmultre_prime, [len(rf), len(re.transpose())])
		
			A21 = 1 + (matrix5 * (1 + matr1))
			
			xfmultrf = xf * rf
			matrice = np.array([xfmultrf, ] * len(Ih)).transpose()			
			xemultre = xe * re                                
			matrice3 = np.array([xemultre, ] * len(Iv))

			A22 = matrice + matrice3
			
			MfnI = MfI * A11 + MbI * A12					
			MbnI = MbI * A21 + MfI * A22
			MfnII = MfII * A11 + MbII * A12
			MbnII = MbII * A21 + MfII * A22
			

			te = ten
			re = ren   
			tf = tfn   
			rf = rfn
			MfI = MfnI 
			MbI = MbnI 
			MfII = MfnII 
			MbII = MbnII

		# Here we add the leaf-air interfaces again for obtaining the final leaf level fluorescences.
		g1 = MbI 
		g2 = MbII
		f1 = MfI 
		f2 = MfII
		Rb = rho + tau ** 2 * r21 / (1 - rho * r21)
		
		transpose = (talf[Iwle] / (1 - r21[Iwle] * Rb[Iwle]))                        
		Xe = np.array([transpose, ] * len(Iv))
		
		division = t21[Iwlf] / (1 - r21[Iwlf] * Rb[Iwlf])
		Xf = np.array([division, ] * len(Ih)).transpose()
		
		mult = ((tau[Iwle] * r21[Iwle]) / (1 - rho[Iwle] * r21[Iwle]))
		Ye = np.array([mult, ] * len(Iv))

		W = tau[Iwlf] * r21[Iwlf] / (1 - rho[Iwlf] * r21[Iwlf])
		Yf = np.array([W, ] * len(Ih)).transpose()
		
		A = Xe * (1 + Ye * Yf) * Xf
		B = Xe * (Ye + Yf) * Xf
		
		g1n = A * g1 + B * f1	
		f1n = A * f1 + B * g1
		g2n = A * g2 + B * f2
		f2n = A * f2 + B * g2
		leafopt['MbI'] = g1n 
		
		leafopt['MbII'] = g2n
		leafopt['MfI'] = f1n
		leafopt['MfII'] = f2n
			
	#q.put(leafopt)
	return leafopt

##################################################################################################################################################	
### TRANSMITTANCE AVERAGE FUNCTION ###
##################################################################################################################################################	
def calctav(alfa, nr):
## -------------------------------------------------------------------------
# # Stern F. (1964), Transmission of isotropic radiation across an
# # interface between two dielectrics, Appl. Opt., 3(1):111-113.
# # Allen W.A. (1973), Transmission of isotropic light across a
# # dielectric surface in two and three dimensions, J. Opt. Soc. Am.,
# # 63(6):664-666.
## -------------------------------------------------------------------------

	rd = np.pi / 180	
	n2 = nr ** 2	
	n3 = n2 + np.ones(len(n2))    	                                                        
	nm = n2 - np.ones(len(n2))
	a = (nr + np.ones(len(nr))) * (nr + np.ones(len(nr))) / 2	
	k = -(n2 - np.ones(len(n2))) * (n2 - np.ones(len(n2))) / 4
	sa = np.sin(alfa * rd)	
	two = 2 * np.ones(len(n3))

	if (alfa == 90):
		b1 = 0
	else:
		b1 = np.sqrt((sa ** 2 - n3 / two) * (sa ** 2 - n3 / two) + k)			          
	
	b2 = sa ** 2 - n3 / 2
	b = b1 - b2
	b3 = b ** 3
	a3 = a ** 3
	ts = (k ** 2 / (6 * b3) + k / b - b / 2) - (k ** 2 / (6 * a3) + k / a - a / 2)

	tp1 = -2 * n2 * (b - a) / (n3 ** 2)
	tp2 = -2 * n2 * n3 * np.log(b / a) / (nm ** 2)
	tp3 = n2 * (np.ones(len(n2)) / b - np.ones(len(n2)) / a) / 2
	tp4 = 16 * n2 ** 2 * (n2 ** 2 + np.ones(len(n2))) * np.log((2 * n3 * b - nm ** 2) / (2 * n3 * a - nm ** 2)) / (n3 ** 3 * nm ** 2)
	tp5 = 16 * n2 ** 3 * (np.ones(len(n2)) / (2 * n3 * b - nm ** 2) - np.ones(len(n2)) / (2 * n3 * a - nm ** 2)) / (n3 ** 3)
	tp = tp1 + tp2 + tp3 + tp4 + tp5
	tav = (ts + tp) / (2 * sa ** 2)

	return tav

##################################################################################################################################################	
### MULTIPROCESSING FUNCTION ###
##################################################################################################################################################	
#def partition(N, p, rank):
#	M = int(N / p)
#	ni = M * rank
#	if rank == p - 1:
#		nf = N 
#	else:
#		nf = (M) + M * rank
#	return ni, nf
#
#def thread_fluspect(spectral, leafbio, opticalParameters):
#	p =  mp.cpu_count()
#	N = len(spectral['wlP'])
#	list_dic_spectral = np.array([])
#	list_dic_opticalParameters = np.array([])
#	for rank in range(p):
#		ni, nf = partition(N, p, rank)	
#		dico = {}
#		dic_opticalParameters = {}
#		dico['wlP'] = spectral['wlP'][ni:nf]
#		dico['wlF'] = spectral['wlF']
#		dico['wlE'] = spectral['wlE']
#		list_dic_spectral = np.append(list_dic_spectral, dico)
#		for key in opticalParameters:
#			dic_opticalParameters[key] = opticalParameters[key][ni:nf]
#		list_dic_opticalParameters = np.append(list_dic_opticalParameters, dic_opticalParameters)
#	process = []
#	queue = []
#	[queue.append(mp.Queue())for i in range(p)]
#	for i in range(p):
#		process.append(mp.Process(target = fluspect_B_CX_P6, args = (list_dic_spectral[i], leafbio, list_dic_opticalParameters[i], queue[i])))	
#	[i.start() for i in process]	
#	[i.join() for i in process]
#	res = []
#	[res.append(i.get()) for i in queue]
	# leafopt = {'tran':np.array([]), 'kChlrel':np.array([]), 'refl':np.array([])}
#	leafopt = {}
	# Initialisation
#	for dic in res: 
#		for key in dic:
#			leafopt[key] = np.array([]) 
	# Fusion of each process results
#	for dic in res:
#		for key in dic:
#			leafopt[key] = np.append(leafopt[key], dic[key])
#	return leafopt


if __name__ == '__main__':
	# Type "python Fluspect_B_CX_P6.py --help" inside a terminal at script location for display help for script.
		
	parser = argparse.ArgumentParser()
	
	# Positional arguments
	parser.add_argument("inputFilePath", help="Absolute path for input database file (example '/home/user/DART/simulation/database/optipar_2015_P6D.txt')") 
	parser.add_argument("outputFolderPath", help="Absolute output folder path, location for output files generated by script (Example '/home/user/DART/simulation/output/' don't forget last separator '/' or '\\' at the end of path)")

	parser.add_argument("chlorophyll", type=float, help="Chlorophyll content [ug cm^-2]")
	parser.add_argument("carotenoid", type=float, help="Carotenoid content [ug cm^-2]")
	parser.add_argument("fractionOfSenescentMatter", type=float, help="Fraction of senescent matter [0-1]")
	parser.add_argument("equivalentWaterThickness", type=float, help="Equivalent water thickness [cm]")
	parser.add_argument("dryMatterContent", type=float, help="Dry matter content [g cm^-2]")
	parser.add_argument("messophyl", type=float, help="Messophyl structural parameter [1.0-3.5]")
	parser.add_argument("chlorophyllFluorescencePSI", type=float, help="Chl. fluorescence quantum yield of PSI (first). The coefficients are independant PSI & PSII efficiencies (not a linear combination) Chl. fluorescence is not simulated if PSI & PSII = 0")
	parser.add_argument("chlorophyllFluorescencePSII", type=float, help="Chl. fluorescence quantum yield of PSII (second). The coefficients are independant PSI & PSII efficiencies (not a linear combination) Chl. fluorescence is not simulated if PSI & PSII = 0")
	parser.add_argument("violaxanthinZeaxanthin", type=float, help="Violaxanthin-Zeaxanthin deepoxidation status [0-1]; 0 ~100# Violaxanthin, 1 ~100# Zeaxanthin Violaxanthin-Zeaxanthin deepoxidation is not simulated if violaxanthinZeaxanthin = -999 ")
	parser.add_argument("anthocyanin", type=float, help="Anthocyanin content [ug cm^-2]; Anthocyanins are not simulated if Can = 0")
	
	# Optional arguments
	parser.add_argument("-prospect", action="store_true", help="Generate prospect output (Leaf_spectrum.txt) in outputFolderPath location")
	parser.add_argument("-fluspect", action="store_true", help="Generate prospect output (Leaf_fluspect.txt) in outputFolderPath location")

	# Optional parametrized arguments
	parser.add_argument("-taskNb", type=int, default=-1, help="Add a task number to the generated files to allow parallel execution")

	args = parser.parse_args()
	
	##################################################################################################################################################	
	### USER DEFINED MODEL INPUTS ###
	##################################################################################################################################################	
	spectral = {}
	leafbio = {}
	opticalParameters = {}
	
	# Biochemical inputs #	
	leafbio['Cab'] = args.chlorophyll  # Chlorophyll content [ug cm^-2]
	leafbio['Cca'] = args.carotenoid  # Carotenoid content [ug cm^-2]	
	leafbio['Cs'] = args.fractionOfSenescentMatter  # Fraction of senescent matter [0-1]				
	leafbio['Cw'] = args.equivalentWaterThickness  # Water column [cm]
	leafbio['Cdm'] = args.dryMatterContent  # Dry matter content [g cm^-2]			
	leafbio['N'] = args.messophyl  # Messophyl structural parameter [1.0-3.5]
	leafbio['fqe'] = np.hstack((args.chlorophyllFluorescencePSI, args.chlorophyllFluorescencePSII))  # Chl. fluorescence quantum yield of PSI (first) & PSII (second), default [.002, .01]
									# The coefficients are independant PSI & PSII efficiencies (not a linear combination)  
									# Chl. fluorescence is not simulated if leafbio.fqe = 0
	leafbio['V2Z'] = args.violaxanthinZeaxanthin  # Violaxanthin-Zeaxanthin deepoxidation status [0-1]; 0 ~100# Violaxanthin, 1 ~100# Zeaxanthin
									# Violaxanthin-Zeaxanthin deepoxidation is not simulated if leafbio.V2Z = -999 
	leafbio['Can'] = args.anthocyanin  # Anthocyanin content [ug cm^-2]; Anthocyanins are not simulated if Can = 0
	
	fileData = np.loadtxt(args.inputFilePath)
	spectral['wlP'] = np.arange(fileData[0][0], fileData[len(fileData) - 1][0] + 1, 1)  # Fluspect simulated wavelengths
	
	spectral['wlE'] = np.arange(400, 751, 1)  # Fluorescence excitation wavelengths
	spectral['wlF'] = np.arange(640, 851, 1)  # Fluorescence emission wavelengths
	
	opticalParameters['nr'] = fileData[:, 1]  # defractive index		
	opticalParameters['Kab'] = fileData[:, 2]  # specific absorption coefficent of Chl. a+b
	opticalParameters['Kca'] = fileData[:, 3]  # specific absorption coefficent of Car. x+c
	opticalParameters['Ks'] = fileData[:, 4]  # specific absorption coefficent of senescent matter
	opticalParameters['Kw'] = fileData[:, 5]  # specific absorption coefficent of water
	opticalParameters['Kdm'] = fileData[:, 6]  # specific absorption coefficent of dry matter
	opticalParameters['phiI'] = fileData[:, 7]  # distribution of PSI chl. fluorescence
	opticalParameters['phiII'] = fileData[:, 8]  # distribution of PSII chl. fluorescence
	opticalParameters['KcaV'] = fileData[:, 9]  # specific absorption coefficent of Violaxanthin
	opticalParameters['KcaZ'] = fileData[:, 10]  #  specific absorption coefficent of Zeaxanthin
	# If leafbio['V2Z'] = -999 then Kca = opticalParameters['Kca'], otherwise Kca = (1-leafbio['V2Z']) * opticalParameters['KcaV'] + leafbio['V2Z'] * opticalParameters['KcaZ']
	opticalParameters['Kan'] = fileData[:, 11]  # specific absorption coefficent of Anthocyanins
	# If leafbio['Can'] = 0 Anthocyanins are not simulated  


	##################################################################################################################################################	
	### Execution of the model ###
	##################################################################################################################################################	
	#leafopt =  thread_fluspect(spectral, leafbio, opticalParameters) 
	leafopt =  fluspect_B_CX_P6(spectral, leafbio, opticalParameters) 

	##################################################################################################################################################	
	### Writting outputs ###
	##################################################################################################################################################
	# # Model outputs:
	# refl ~ leaf reflectance per simulated wavelength
	# tran ~ leaf transmittance per simulated wavelength
	# kChlrel ~ absorption of chlorophyll content relative to total leaf absorbance (required likely for SCOPE)
	# MbI ~ backward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by PSI  
	# MbII ~ backward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by PSII
	# MfI ~ forward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by PSI  
	# MfII ~ forward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by PSII
	#
	# # Content files:
	# Leaf_spectrum.txt = wlP | refl | tran
	# Leaf_fluxSpec.txt = MbI matrix, MbII matrix, MfI matrix, MfII matrix.

	# Add taskNb to files names (// execution)
	leafSpectrum = "Leaf_spectrum.txt"	
	leafFluspect = "Leaf_fluspect.txt"
	if args.taskNb > -1:
		leafSpectrum = str(args.taskNb) + "_" + leafSpectrum		
		leafFluspect = str(args.taskNb) + "_" + leafFluspect

	# Write Leaf_spectrum.txt
	if args.prospect:
		spectrum_data = np.zeros(len(spectral['wlP']), dtype=[('wavelength', float), ('refl', float), ('tran', float)])
		spectrum_data['wavelength'] = spectral['wlP']
		spectrum_data['refl'] = leafopt["refl"]
		spectrum_data['tran'] = leafopt["tran"]	
		np.savetxt((args.outputFolderPath + leafSpectrum), spectrum_data, delimiter=" ")
	
	# Write Leaf_fluxSpec.txt
	if args.fluspect:
		with open((args.outputFolderPath + leafFluspect), 'w') as f:
			np.savetxt(f, leafopt["MbI"])
			f.write("\n")
			np.savetxt(f, leafopt["MbII"])
			f.write("\n")
			np.savetxt(f, leafopt["MfI"])
			f.write("\n")		
			np.savetxt(f, leafopt["MfII"])
			f.write("\n")
		
	# # Additional outputs not produced originally by the model, but identified by ZM as useful: 
	if len(leafbio['fqe']) == len(np.where(leafbio['fqe'] > 0.0)[0]):
		leafopt['Mb'] = leafopt['MbI'] + leafopt['MbII']  # Mb ~ Total backward Fs per excitation wavelength
		leafopt['Mf'] = leafopt['MfI'] + leafopt['MfII']  # Mf ~ Total forward Fs per excitation wavelength
		leafopt['MbPAR'] = leafopt['Mb'].sum(axis=1, dtype='float')  # MbPAR ~ Total backward Fs of total PAR irradiation (400-750 nm)
		leafopt['MfPAR'] = leafopt['Mf'].sum(axis=1, dtype='float')  # MfPAR ~ Total forward Fs of total PAR irradiation (400-750 nm)
