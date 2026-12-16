///////////////////////////////////////////////////////////////////////////////
// MuldeR's Utilities for Qt
// Copyright (C) 2004-2026 LoRd_MuldeR <MuldeR2@GMX.de>
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
//
// http://www.gnu.org/licenses/lgpl-2.1.txt
//////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <MUtils/Global.h>

#include <QRegularExpression>

namespace MUtils
{
	/** \brief Thin wrapper around QRegularExpression, which remembers the last match. Replaces the QRegExp class, which has been removed in Qt 6. */
	class RegExp
	{
	public:
		explicit RegExp(const QString &pattern, const Qt::CaseSensitivity cs = Qt::CaseSensitive)
		:
			m_regex(pattern, (cs == Qt::CaseInsensitive) ? QRegularExpression::CaseInsensitiveOption : QRegularExpression::NoPatternOption)
		{
			Q_ASSERT(m_regex.isValid());
		}

		/** \brief Search for the *first* match, returns the position of the match or `-1` */
		int indexIn(const QString &str, const int offset = 0)
		{
			m_match = QRegularExpressionMatch();
			return int(str.indexOf(m_regex, offset, &m_match));
		}

		/** \brief Search for the *last* match, returns the position of the match or `-1` */
		int lastIndexIn(const QString &str)
		{
			m_match = QRegularExpressionMatch();
			return int(str.lastIndexOf(m_regex, &m_match));
		}

		QString cap(const int nth = 0) const { return m_match.captured(nth); }
		QStringList capturedTexts(void) const { return m_match.capturedTexts(); }

	private:
		const QRegularExpression m_regex;
		QRegularExpressionMatch m_match;
	};
}
