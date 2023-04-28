/*
 * Copyright (C) 2023, KylinSoft Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */
#ifndef PERCENTAGELABEL_H
#define PERCENTAGELABEL_H

#include <QObject>
#include <QLabel>
#include <QGSettings>

class PercentageLabel : public QLabel
{
    Q_OBJECT
public:
    explicit PercentageLabel();

private:
    void setFontsize();
    void watchGsetting();

    QFont ft;
    int  m_sysFontSize = 12;
Q_SIGNALS:

};

#endif // PERCENTAGELABEL_H
