#!/usr/bin/env python
# -*-coding: utf8 -*-
##################################################################################################################################################
#  The function calculates reflectance and transmittance spectra of a leaf using FLUSPECT and four excitation-fluorescence matrices
# as designed by Wout Verhoef, Christiaan van der Tol (tol@itc.nl), Joris Timmermans: version FLUSPECT_B_CX. 
# 
# Inclusion of Anthocyanin pigments according to PROSPECT 6 (D) of Jean-Baptiste Feret (jean-baptiste.feret@teledetection.fr)
# was implemented by Zbynek Malenovsky (zbynek.malenovsky@gmail.com) and Ghania Medjdoub in January 2015: version FLUSPECT_B_CX_P6.
#
# Inclusion of the carbon-based dry matter content (Cbc) and the nitrogen-based dry matter protein content (Cp) according to PROSPECT-PRO
# and replacement of the separated fluorescence quantum efficiencies for PSI (phiI) and PSII (phiII) by a single combined input (phi) 
# was implemented by Zbynek Malenovsky (zbynek.malenovsky@gmail.com) in June 2021: version Fluspect_B_CX_PRO.
#
# usage:
# [leafopt] = fluspect_B_CX_PRO(spectral,leafbio,opticalParameters)
# 
# inputs:
# Cab         = leafbio['Cab']    # Chlorophyll content [ug cm^-2]; default = 40
# Cca         = leafbio['Cca']    # Carotenoid content [ug cm^-2]; default = 10
# V2Z         = leafbio['V2Z']    # Violaxanthin - Zeaxanthin transition status [0-1]; default = 0; not simulated if V2Z = -999
# Can         = leafbio['Can']    # Anthocyanin content [ug cm^-2]; default = 15; not simulated if Can = 0                               
# Cw          = leafbio['Cw']     # Water column [cm]; default = 0.012
# Cdm         = leafbio['Cdm']    # Dry matter content [g cm^-2]; default = 0.01; if Cdm = 0 then Cbc and Cp are used instead
# Cs          = leafbio['Cs']     # Fraction of senescent matter [0-1]; default = 0
# Cbc         = leafbio['Cbc']    # Carbon-based dry matter constituents' content [g.cm-2]; default = 0.009; simulated only if Cdm = 0 	
# Cp          = leafbio['Cp']     # Nitrogen-based dry matter protein content [g.cm-2]; default = = 0.001; simulated only if Cdm = 0
# N           = leafbio['N']      # Messophyl structural parameter [1.0-3.5]; default = 1.5
# fqe         = leafbio['fqe']    # Chl. fluorescence quantum yield of combined PSI and PSII; default = 0.025, not simulated if fqe = 0
#
# required optical parameters:                                
# nr          = opticalParameters['nr']     # defractive index
# Kdm         = opticalParameters['Kdm']    # specific absorption coefficent of dry matter
# Kab         = opticalParameters['Kab']    # specific absorption coefficent of Chl. a+b
# Kca         = opticalParameters['Kca']    # specific absorption coefficent of Car. x+c
# KcaV        = opticalParameters['KcaV']   # specific absorption coefficent of Violaxanthin 
# KcaZ        = opticalParameters['KcaZ']   # specific absorption coefficent of Zeaxanthin
# Kan         = opticalParameters['Kan']    # specific absorption coefficent of Anthocyanins
# Kw          = opticalParameters['Kw']     # specific absorption coefficent of water
# Ks          = opticalParameters['Ks']     # specific absorption coefficent of scenescent matter
# Kp          = opticalParameters['Kp']     # specific absorption coefficent of nitrogen-based proteins
# Kbc         = opticalParameters['Kbc']    # specific absorption coefficent of carbon-based dry matter
# phi         = opticalParameters['phi']    # combined distribution of PSI and PSII chl. fluorescence
#
# outputs:
# refl        = leafopt['refl']  	# reflectance
# tran        = leafopt['trans'] 	# transmittance
# Mb                             	# backward scattering fluorescence matrix for both PSI and PSII together
# Mf                             	# forward scattering fluorescence matrix for both PSI and PSII together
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

import sqlite3
import os
import sys
import time
#import multiprocessing as mp

##################################################################################################################################################	
### FLUSPECT/PROSPECT MODEL FUNCTION ###
##################################################################################################################################################	
#def  fluspect_B_CX_PRO(spectral, leafbio, opticalParameters, q):
def  fluspect_B_CX_PRO(spectral, leafbio, opticalParameters):
	# fixed parameter for the fluorescence module
	ndub = 15  # number of doublings applied

	# decision about inclusion of Viola-/Zea-xanthin transformation
	if leafbio['V2Z'] == -999:
		# Use old Kca spectrum if -999 is given as input
		Kca = opticalParameters['Kca']         
	else:
		# Otherwise make linear combination based on V2Z
		# For V2Z going from 0 to 1 we go from Zea 0 to 1
		Kca = (1 - leafbio['V2Z']) * opticalParameters['KcaV'] + leafbio['V2Z'] * opticalParameters['KcaZ']    

	# decision about inclusion of nitrogen-based proteins and carbon-based constituents
	if leafbio['Cdm'] > 0.0:	# If Cmd > 0 then Cbc and Cp are not used, if Cmd = 0 then they replace Cmd, therefore:
		Kp = 0 * opticalParameters['Kp']
		Kbc = 0 * opticalParameters['Kbc']
		Kdm = opticalParameters['Kdm']
	else:
		Kp = opticalParameters['Kp']
		Kbc = opticalParameters['Kbc']
		Kdm = 0 * opticalParameters['Kdm']

	# # PROSPECT calculations
	# Computation of a Fluspect compact leaf layer absorption extended by Anthocyanins (Can*Kan) as in PROSPECT PRO
	Kall = (leafbio['Cab'] * opticalParameters['Kab'] + leafbio['Cca'] * Kca + leafbio['Can'] * opticalParameters['Kan'] + \
	leafbio['Cdm'] * Kdm + leafbio['Cp'] * Kp + leafbio['Cbc'] * Kbc + \
	leafbio['Cw'] * opticalParameters['Kw'] + leafbio['Cs'] * opticalParameters['Ks']) / leafbio['N']         
	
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
	kCarrel = np.zeros(len(t1))
	kCarrel[j] = leafbio['Cca'] * opticalParameters['Kca'][j] / (Kall[j] * leafbio['N'])       
	
	# # Reflectance and transmittance at the interface:
	## -------------------------------------------------------------------------
	# # Allen W.A., Gausman H.W., Richardson A.J., Thomas J.R. (1969),
	# # Interaction of isotropic ligth with a compact plant leaf, J. Opt.
	# # Soc. Am., 59(10):1376-1379.
	## -------------------------------------------------------------------------
	# # Cone incidence angle (talf) was changed from 59 to 40 (as in PROSPECT PRO) 
	# # in accordance with leaf surface-light interacption experiments: 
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
	leafopt["kCarrel"] = kCarrel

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
	#if len(leafbio['fqe']) == len(np.where(leafbio['fqe'] > 0.0)[0]):
	if leafbio['fqe'] > 0.0:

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

		u1 = ((0.5 * opticalParameters['phi'][Iwlf]) * eps)
		u2 = kChl[Iwle].transpose()		
	
		u1multu2 = [iii * jjj for iii in u1 for jjj in u2]
		matrix2 = np.reshape(u1multu2, [len(u1), len(u2)])
		mf1 = matrix2 * sigmoid

		Mf = leafbio['fqe'] * mf1
		Mb = leafbio['fqe'] * mf1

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
			
			Mfn = Mf * A11 + Mb * A12					
			Mbn = Mb * A21 + Mf * A22
			
			te = ten
			re = ren   
			tf = tfn   
			rf = rfn
			Mf = Mfn 
			Mb = Mbn 

		# Here we add the leaf-air interfaces again for obtaining the final leaf level fluorescences.
		g = Mb
		f = Mf
		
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
		
		gn = A * g + B * f	
		fn = A * f + B * g
		leafopt['Mb'] = gn
		leafopt['Mf'] = fn
			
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
### PHASE DATABASE GENERATION ###
##################################################################################################################################################	

class Fluspect_DbInsert(object):
	def __init__(self, pathToDB):
		self._pathToDB = None
		self._connexionDB = None
		self._cursorDB = None
		if (os.path.exists(pathToDB)):
			os.remove(pathToDB)
		self.openConnexion(pathToDB)

	def openConnexion(self, pathToDB):
		if (self._connexionDB == None):
			self._pathToDB = pathToDB
			self._connexionDB = sqlite3.connect(self._pathToDB)
			self._connexionDB.row_factory = sqlite3.Row
			self._cursorDB = self._connexionDB.cursor()
			self._cursorDB.execute("PRAGMA temp_store=MEMORY")
			self._cursorDB.execute("PRAGMA main.page_size = 4096")
			self._cursorDB.execute("PRAGMA main.cache_size=10000")
			self._cursorDB.execute("PRAGMA main.synchronous=NORMAL")
			self._cursorDB.execute("PRAGMA main.journal_mode=OFF")
			self._cursorDB.execute("PRAGMA main.cache_size=5000")
		else:
			print("Warning : You try to connect into an existing connection.")
			
	def closeConnexion(self):
		# Sauvegarder les modifications sur la base (commit)
		self._connexionDB.commit()
		# Fermer la connexion
		self._cursorDB.close()
	
	def run(self, tableName,fileContent):
		self.createTable(tableName)
		for line in fileContent:
			wavelength = line[0]
			reflectance = line[1]
			diffuse_transmittance = 0.0
			direct_transmittance = line[2]
			self.insertElementInDatabase(wavelength, reflectance, diffuse_transmittance, direct_transmittance, tableName)	
		self.closeConnexion()

	def createTable(self, tableName):
		query = "   CREATE TABLE " + tableName + " \
					(id INTEGER NOT NULL PRIMARY KEY AUTOINCREMENT,wavelength DOUBLE,reflectance DOUBLE,direct_transmittance DOUBLE,diffuse_transmittance DOUBLE)"
		self._cursorDB.execute(query, [])

	def insertElementInDatabase(self, wavelength, reflectance, diffuse_transmittance, direct_transmittance, tableName):
		query = "   INSERT INTO " + tableName + " \
					(wavelength, \
					reflectance, \
					diffuse_transmittance, \
					direct_transmittance ) \
					VALUES(" + str(wavelength/1000) + ", \
					" + str(reflectance*100) + ", \
					" + str(direct_transmittance*100) + ", \
					" + str(diffuse_transmittance*100) + " )"
		self._cursorDB.execute(query, [])
		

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
#		process.append(mp.Process(target = fluspect_B_CX_PRO, args = (list_dic_spectral[i], leafbio, list_dic_opticalParameters[i], queue[i])))	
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
	# Type "python Fluspect_B_CX_PRO.py --help" inside a terminal at script location for display help for script.
# 	beginTimeProcess = int(round(time.time() * 1000))
		
	parser = argparse.ArgumentParser()
	
	# Positional arguments
	parser.add_argument("inputFilePath", help="Absolute path for input database file (example '/home/user/DART/simulation/database/Optipar2021_ProspectPRO.txt')") 
	parser.add_argument("outputFolderPath", help="Absolute output folder path, location for output files generated by script (Example '/home/user/DART/simulation/output/' don't forget last separator '/' or '\\' at the end of path)")

	parser.add_argument("chlorophyll", type=float, help="Chlorophyll content [ug cm^-2]")
	parser.add_argument("carotenoid", type=float, help="Carotenoid content [ug cm^-2]")
	parser.add_argument("fractionOfSenescentMatter", type=float, help="Fraction of senescent matter [0-1]")
	parser.add_argument("equivalentWaterThickness", type=float, help="Equivalent water thickness [cm]")
	parser.add_argument("dryMatterContent", type=float, help="Dry matter content [g cm^-2]; If Dry matter content = 0 then Carbon-based and Nitrogen-based dry matter contents are used instead")
	parser.add_argument("messophyl", type=float, help="Messophyl structural parameter [1.0-3.5]")
	parser.add_argument("chlorophyllFluorescence", type=float, help="Chl. fluorescence quantum yield (fqe) combined for both PSI and PSII. Chl. fluorescence is not simulated if fqe = 0")
	parser.add_argument("violaxanthinZeaxanthin", type=float, help="Violaxanthin-Zeaxanthin deepoxidation status [0-1]; 0 ~100# Violaxanthin, 1 ~100# Zeaxanthin Violaxanthin-Zeaxanthin deepoxidation is not simulated if violaxanthinZeaxanthin = -999 ")
	parser.add_argument("anthocyanin", type=float, help="Anthocyanin content [ug cm^-2]; Anthocyanins are not simulated if Can = 0")
	parser.add_argument("carbonConstituents", type=float, help="Carbon-based dry matter content [g.cm^-2]; Simulated only if Dry matter content = 0")
	parser.add_argument("nitrogenProteins", type=float, help="Nitrogen-based dry matter protein content [g.cm^-2], Simulated only if Cdm = 0")
	
	# Optional arguments
	parser.add_argument("-prospect", action="store_true", help="Generate prospect output (Leaf_spectrum.txt) in outputFolderPath location")
	parser.add_argument("-prospectDatabase", action="store_true", help="Generate prospect output in outputFolderPath database")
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
	leafbio['Cdm'] = args.dryMatterContent  # Dry matter content [g cm^-2] # If Cdm = 0 then Cbc and Cp are used instead			
	leafbio['N'] = args.messophyl  # Messophyl structural parameter [1.0-3.5]
	leafbio['fqe'] = args.chlorophyllFluorescence  # Chl. fluorescence quantum yield combined for both PSI and PSII, default = .025
									# Chl. fluorescence is not simulated if leafbio.fqe = 0
	leafbio['V2Z'] = args.violaxanthinZeaxanthin  # Violaxanthin-Zeaxanthin deepoxidation status [0-1]; 0 ~100# Violaxanthin, 1 ~100# Zeaxanthin
									# Violaxanthin-Zeaxanthin deepoxidation is not simulated if leafbio.V2Z = -999 
	leafbio['Can'] = args.anthocyanin  # Anthocyanin content [ug cm^-2]; Anthocyanins are not simulated if Can = 0
	leafbio['Cbc'] = args.carbonConstituents  # Carbon-based dry matter constituents' content [g.cm-2] #  Simulated only if Cdm = 0
	leafbio['Cp'] = args.nitrogenProteins  # Nitrogen-based dry matter protein content [g.cm-2] # Simulated only if Cdm = 0
	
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
	# opticalParameters['phiI'] = fileData[:, 7]  # distribution of PSI chl. fluorescence
	# opticalParameters['phiII'] = fileData[:, 8]  # distribution of PSII chl. fluorescence
	opticalParameters['KcaV'] = fileData[:, 9]  # specific absorption coefficent of Violaxanthin
	opticalParameters['KcaZ'] = fileData[:, 10]  #  specific absorption coefficent of Zeaxanthin
	# If leafbio['V2Z'] = -999 then Kca = opticalParameters['Kca'], otherwise Kca = (1-leafbio['V2Z']) * opticalParameters['KcaV'] + leafbio['V2Z'] * opticalParameters['KcaZ']
	opticalParameters['Kan'] = fileData[:, 11]  # specific absorption coefficent of Anthocyanins
	# If leafbio['Can'] = 0 Anthocyanins are not simulated  
	opticalParameters['phi'] = fileData[:, 12]  # distribution of combined PSI and PSII chl. fluorescence
	opticalParameters['Kp'] = fileData[:, 13]  # specific absorption coefficent of Nitrogen-based proteins
	opticalParameters['Kbc'] = fileData[:, 14]  # specific absorption coefficent of Carbon-based dry matter constituents
	
	##################################################################################################################################################	
	### Execution of the model ###
	##################################################################################################################################################	
	#leafopt =  thread_fluspect(spectral, leafbio, opticalParameters) 
	leafopt =  fluspect_B_CX_PRO(spectral, leafbio, opticalParameters) 

	##################################################################################################################################################	
	### Writting outputs ###
	##################################################################################################################################################
	# # Model outputs:
	# refl ~ leaf reflectance per simulated wavelength
	# tran ~ leaf transmittance per simulated wavelength
	# kChlrel ~ absorption by chlorophyll content relative to total leaf absorbance (required likely for SCOPE)
	# kCarrel ~ absorption by carotenoid content relative to total leaf absorbance (required likely for SCOPE)
	# Mb ~ backward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by both PSI and PSII together
	# Mf ~ forward Fs produced for each fluorescence wavelength (wlF) per excitation wavelength (wlE) by both PSI and PSII together
	#
	# # Content files:
	# Leaf_spectrum.txt = wlP | refl | tran
	# Leaf_fluxSpec.txt = Mb matrix, Mf matrix.

	# Add taskNb to files names (// execution)
	leafSpectrum = "Leaf_spectrum.txt"	
	leafFluspect = "Leaf_fluspect.txt"
	if args.taskNb > -1:
		leafSpectrum = str(args.taskNb) + "_" + leafSpectrum		
		leafFluspect = str(args.taskNb) + "_" + leafFluspect

	# Write Leaf_spectrum.txt
	if args.prospect or args.prospectDatabase:
		spectrum_data = np.zeros(len(spectral['wlP']), dtype=[('wavelength', float), ('refl', float), ('tran', float)])
		spectrum_data['wavelength'] = spectral['wlP']
		spectrum_data['refl'] = leafopt["refl"]
		spectrum_data['tran'] = leafopt["tran"]	
		if args.prospect:
			np.savetxt((args.outputFolderPath + leafSpectrum), spectrum_data, delimiter=" ")
		if args.prospectDatabase:
			app = Fluspect_DbInsert(args.outputFolderPath)
			app.run("Model", spectrum_data)
				
	# Write Leaf_fluxSpec.txt
	if args.fluspect:
		with open((args.outputFolderPath + leafFluspect), 'w') as f:
			np.savetxt(f, leafopt["Mb"])
			f.write("\n")
			np.savetxt(f, leafopt["Mf"])
			f.write("\n")		
		
	# # Additional outputs not produced originally by the Fluspect model, but useful to users: 
	if leafbio['fqe'] > 0.0:
		leafopt['MbPAR'] = leafopt['Mb'].sum(axis=1, dtype='float')  # MbPAR ~ Total backward Fs of total PAR irradiation (400-750 nm)
		leafopt['MfPAR'] = leafopt['Mf'].sum(axis=1, dtype='float')  # MfPAR ~ Total forward Fs of total PAR irradiation (400-750 nm)

# 	if args.prospectDatabase:
# 		endTimeProcess = int(round(time.time() * 1000))
# 		print("Prospect with database time process :"+str(np.floor(endTimeProcess-beginTimeProcess))+" ms")
