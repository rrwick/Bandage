//Copyright 2017 Ryan Wick

//This file is part of Bandage

//Bandage is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//Bandage is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

//You should have received a copy of the GNU General Public License
//along with Bandage.  If not, see <http://www.gnu.org/licenses/>.


#ifndef BLASTQUERIES_H
#define BLASTQUERIES_H

#include <vector>
#include "blastquery.h"
#include "../program/globals.h"

class BlastQueries
{
public:
    BlastQueries();
    ~BlastQueries();

    std::vector<BlastQuery *> m_queries;

    BlastQuery * getQueryFromName(QString queryName);

    QString writeTempFile(const QString &filename, SequenceType type) const;
    void addQuery(BlastQuery * newQuery);
    QString renameQuery(BlastQuery * newQuery, QString newName);
    void clearAllQueries();
    void clearSomeQueries(std::vector<BlastQuery *> queriesToRemove);
    void searchOccurred();
    void clearSearchResults();
    int getQueryCount();
    int getQueryCountWithAtLeastOnePath();
    int getQueryPathCount();
    int getQueryCount(SequenceType sequenceType);
    bool isQueryPresent(BlastQuery * query);
    void findQueryPaths();

    std::vector<QColor> m_presetColours;

private:
    QString getUniqueName(QString name);

};

#endif // BLASTQUERIES_H
