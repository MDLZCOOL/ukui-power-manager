/*
 * Copyright 2025 KylinSoft Co., Ltd.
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
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef HARDWAREREADER_H
#define HARDWAREREADER_H

#include <QString>

#define UPM_CPU_INFO_FILE         QStringLiteral("/proc/cpuinfo")
class HardwareReader
{
public:
    HardwareReader();
    ~HardwareReader();

    static HardwareReader* instance();

    bool isPanguM900() const;
    bool isPgwDevice() const;
    bool isFlemingX();

private:
    QString executeCommand(const QString &command) const;
    QString getSystemProductName();
    bool readFile(const QString &filePath, QString &content);
    void getCpuType();

    static HardwareReader* m_instance;
    QString m_cpuType;
};


#endif // HARDWAREREADER_H