///////////////////////////////////////////////////////////////////////////////
// Simple x264 Launcher
// Copyright (C) 2004-2024 LoRd_MuldeR <MuldeR2@GMX.de>
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//
// http://www.gnu.org/licenses/gpl-2.0.txt
///////////////////////////////////////////////////////////////////////////////

#include "avisynth_check.h"

//Internal
#include "global.h"
#include "model_sysinfo.h"

//MUtils
#include <MUtils/Global.h>
#include <MUtils/OSSupport.h>

//Qt
#include <QDir>
#include <QFile>
#include <QStringList>
#include <QtEndian>

//Const
static const char *const AVS_DLL_NAME = "avisynth.dll";
static const quint16 PE_MACHINE_X86 = 0x014C;
static const quint16 PE_MACHINE_X64 = 0x8664;

#define ARCH_NAME(X) ((X) ? "x64" : "x86")
#define BOOLIFY(X) ((X) ? '1' : '0')

//-------------------------------------
// Auxilary functions
//-------------------------------------

/*
 * Read the machine type from the PE header, returns zero if the file is *not* a valid PE file
 */
static quint16 getMachineType(const QString &fileName)
{
	QFile file(fileName);
	if(!file.open(QIODevice::ReadOnly))
	{
		return 0;
	}

	const QByteArray dosHeader = file.read(64);
	if((dosHeader.size() != 64) || (!dosHeader.startsWith("MZ")))
	{
		return 0;
	}

	if(!file.seek(qFromLittleEndian<quint32>(dosHeader.constData() + 60)))
	{
		return 0;
	}

	const QByteArray peHeader = file.read(6);
	if((peHeader.size() != 6) || (!peHeader.startsWith(QByteArray("PE\0\0", 4))))
	{
		return 0;
	}

	return qFromLittleEndian<quint16>(peHeader.constData() + 4);
}

/*
 * Check whether the directory contains a suitable Avisynth DLL
 */
static bool checkDirectory(const QString &directory, const bool x64)
{
	const QFileInfo dllFile(QDir(directory), QString::fromLatin1(AVS_DLL_NAME));
	if(!(dllFile.exists() && dllFile.isFile()))
	{
		return false;
	}

	const QString dllPath = dllFile.absoluteFilePath();
	if(getMachineType(dllPath) != (x64 ? PE_MACHINE_X64 : PE_MACHINE_X86))
	{
		return false;
	}

	quint16 major = 0, minor = 0, patch = 0;
	if(MUtils::OS::get_file_version(QDir::toNativeSeparators(dllPath), &major, &minor, &patch))
	{
		if((major < 2) || ((major == 2) && (minor < 5)))
		{
			qWarning("Avisynth version %u.%u.%u is too old, ignoring: %s", major, minor, patch, MUTILS_UTF8(dllPath));
			return false;
		}
		qDebug("Avisynth %s was detected successfully (version: %u.%u.%u).", ARCH_NAME(x64), major, minor, patch);
	}
	else
	{
		qDebug("Avisynth %s was detected successfully (unknown version).", ARCH_NAME(x64));
	}

	qDebug("Avisynth DLL path: %s", MUTILS_UTF8(dllPath));
	return true;
}

/*
 * Look for Avisynth in all the locations where the encoder is going to find it
 */
static bool findAvisynth(const SysinfoModel *const sysinfo, const bool x64, QString &portablePath)
{
	//Next to the encoder binary
	if(checkDirectory(QString("%1/toolset/%2").arg(sysinfo->getAppPath(), ARCH_NAME(x64)), x64))
	{
		return true;
	}

	//System directory
	const QString &systemPath = MUtils::OS::known_folder(x64 ? MUtils::OS::FOLDER_SYSTEM_DEF : MUtils::OS::FOLDER_SYSTEM_X86);
	if((!systemPath.isEmpty()) && checkDirectory(systemPath, x64))
	{
		return true;
	}

	//"Portable" Avisynth version
	const QString avsPortableDir = QString("%1/extra/Avisynth").arg(sysinfo->getAppPath());
	if(checkDirectory(QString("%1/%2").arg(avsPortableDir, ARCH_NAME(x64)), x64))
	{
		portablePath = avsPortableDir;
		return true;
	}

	//PATH environment variable
	const QStringList searchPath = qEnvironmentVariable("PATH").split(QLatin1Char(';'), Qt::SkipEmptyParts);
	for(QStringList::ConstIterator iter = searchPath.constBegin(); iter != searchPath.constEnd(); iter++)
	{
		if(checkDirectory(QDir::fromNativeSeparators(iter->trimmed()), x64))
		{
			return true;
		}
	}

	qDebug("Avisynth %s was *not* found!", ARCH_NAME(x64));
	return false;
}

//-------------------------------------
// External API
//-------------------------------------

void AvisynthCheck::detect(SysinfoModel *const sysinfo)
{
	sysinfo->clearAvisynth();

	QString portablePath;
	const bool haveX86 = findAvisynth(sysinfo, false, portablePath);
	const bool haveX64 = sysinfo->getCPUFeatures(SysinfoModel::CPUFeatures_X64) && findAvisynth(sysinfo, true, portablePath);

	if(haveX86 || haveX64)
	{
		sysinfo->setAvisynth(SysinfoModel::Avisynth_X86, haveX86);
		sysinfo->setAvisynth(SysinfoModel::Avisynth_X64, haveX64);
		sysinfo->setAVSPath(portablePath);
		qDebug("Avisynth support is officially enabled now! [x86=%c, x64=%c]", BOOLIFY(haveX86), BOOLIFY(haveX64));
	}
	else
	{
		qWarning("Avisynth could not be found -> Avisynth support disabled!");
	}
}
