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

#include "thread_binaries.h"

#include <QLibrary>
#include <QEventLoop>
#include <QTimer>
#include <QSet>
#include <QMutexLocker>
#include <QApplication>
#include <QProcess>
#include <QDir>

//Internal
#include "global.h"
#include "model_sysinfo.h"
#include "encoder_factory.h"

//MUtils
#include <MUtils/Global.h>
#include <MUtils/OSSupport.h>

//Static
QMutex BinariesCheckThread::m_binLock;
QList<QSharedPointer<QFile>> BinariesCheckThread::m_binFiles;

//Whatever
#define NEXT(X) ((*reinterpret_cast<int*>(&(X)))++)

//-------------------------------------
// External API
//-------------------------------------

bool BinariesCheckThread::check(SysinfoModel *const sysinfo, QStringList &brokenFiles)
{
	QMutexLocker lock(&m_binLock);

	QEventLoop loop;
	BinariesCheckThread thread(sysinfo);

	QApplication::setOverrideCursor(QCursor(Qt::WaitCursor));

	connect(&thread, SIGNAL(finished()),   &loop, SLOT(quit()));
	
	thread.start();
	QTimer::singleShot(30000, &loop, SLOT(quit()));
	
	qDebug("Binaries checker thread has been created, please wait...");
	loop.exec(QEventLoop::ExcludeUserInputEvents);
	qDebug("Binaries checker thread finished.");

	QApplication::restoreOverrideCursor();

	if(!thread.wait(5000))
	{
		qWarning("Binaries checker thread encountered timeout -> probably deadlock!");
		thread.terminate();
		thread.wait();
		return false;
	}

	if(thread.getException())
	{
		qWarning("Binaries checker thread encountered an exception !!!");
		return false;
	}
	
	sysinfo->setEncoders(thread.getEncoders());
	brokenFiles = thread.getBrokenFiles();

	return !thread.getEncoders().isEmpty();
}

//-------------------------------------
// Thread class
//-------------------------------------

BinariesCheckThread::BinariesCheckThread(const SysinfoModel *const sysinfo)
:
	m_sysinfo(sysinfo)
{
}

BinariesCheckThread::~BinariesCheckThread(void)
{
}

void BinariesCheckThread::run(void)
{
	m_encoders.clear();
	m_brokenFiles.clear();
	StarupThread::run();
}

int BinariesCheckThread::threadMain(void)
{
	//Look for the available encoders
	for(OptionsModel::EncType encdr = OptionsModel::EncType_MIN; encdr <= OptionsModel::EncType_MAX; NEXT(encdr))
	{
		const AbstractEncoderInfo &encInfo = EncoderFactory::getEncoderInfo(encdr);
		const quint32 archCount = encInfo.getArchitectures().count();
		const quint32 variantCount = encInfo.getVariants().count();
		for (quint32 archIdx = 0; archIdx < archCount; ++archIdx)
		{
			//Create list of all binary files that are required by this encoder
			QStringList binaries, libraries;
			for (quint32 varntIdx = 0; varntIdx < variantCount; ++varntIdx)
			{
				binaries  << encInfo.getBinaryPath(m_sysinfo, archIdx, varntIdx);
				libraries << encInfo.getDependencies(m_sysinfo, archIdx, varntIdx);
			}
			binaries.removeDuplicates();
			libraries.removeDuplicates();

			//Encoder is not installed?
			if(!QFileInfo(binaries.first()).exists())
			{
				qDebug("Encoder is *not* installed: %s", MUTILS_UTF8(binaries.first()));
				continue;
			}

			//Actually validate the binaries
			QList<QSharedPointer<QFile>> files;
			bool complete = true;
			const QStringList fileNames = binaries + libraries;
			for(int i = 0; i < fileNames.count(); ++i)
			{
				const QSharedPointer<QFile> file = openBinary(fileNames.at(i), i >= binaries.count());
				if(file.isNull())
				{
					m_brokenFiles << fileNames.at(i);
					complete = false;
					continue;
				}
				files << file;
			}

			//Keep the files open, so that they can not be modified
			if(complete)
			{
				m_encoders << qMakePair(quint32(encdr), archIdx);
				m_binFiles << files;
			}
		}
	}

	return m_encoders.isEmpty() ? 0 : 1;
}

//-------------------------------------
// Internal functions
//-------------------------------------

QSharedPointer<QFile> BinariesCheckThread::openBinary(const QString &fileName, const bool library)
{
	qDebug("%s", MUTILS_UTF8(fileName));

	const QSharedPointer<QFile> file(new QFile(fileName));
	if(!file->open(QIODevice::ReadOnly))
	{
		qWarning("Required tool could not be found or access denied:\n%s\n", MUTILS_UTF8(fileName));
		return QSharedPointer<QFile>();
	}

	if(!(library ? MUtils::OS::is_library_file(fileName) : MUtils::OS::is_executable_file(fileName)))
	{
		qWarning("Required tool does NOT look like a valid Win32/Win64 %s:\n%s\n", library ? "library" : "binary", MUTILS_UTF8(fileName));
		return QSharedPointer<QFile>();
	}

	return file;
}
