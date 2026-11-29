/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "bowpressuresettingsmodel.h"

#include "translation.h"

using namespace mu::propertiespanel;
using namespace mu::engraving;

BowPressureSettingsModel::BowPressureSettingsModel(QObject* parent, const muse::modularity::ContextPtr& iocCtx,
                                                   IElementRepositoryService* repository)
    : PropertiesPanelAbstractModel(parent, iocCtx, repository, mu::engraving::ElementType::BOW_PRESSURE)
{
    setModelType(PropertiesPanelModelType::TYPE_BOW_PRESSURE);
    setTitle(muse::qtrc("propertiespanel", "Bow pressure triangle"));

    createProperties();
}

PropertyItem* BowPressureSettingsModel::height() const
{
    return m_height;
}

PropertyItem* BowPressureSettingsModel::placement() const
{
    return m_placement;
}

void BowPressureSettingsModel::createProperties()
{
    m_height = buildPropertyItem(mu::engraving::Pid::BOW_PRESSURE_HEIGHT);
    m_placement = buildPropertyItem(mu::engraving::Pid::PLACEMENT);
}

void BowPressureSettingsModel::loadProperties()
{
    static const PropertyIdSet propertyIdSet {
        Pid::BOW_PRESSURE_HEIGHT,
        Pid::PLACEMENT,
    };

    loadProperties(propertyIdSet);
}

void BowPressureSettingsModel::onNotationChanged(const PropertyIdSet& changedPropertyIdSet, const StyleIdSet&)
{
    loadProperties(changedPropertyIdSet);
}

void BowPressureSettingsModel::loadProperties(const PropertyIdSet& propertyIdSet)
{
    if (muse::contains(propertyIdSet, Pid::BOW_PRESSURE_HEIGHT)) {
        loadPropertyItem(m_height, formatDoubleFunc);
    }

    if (muse::contains(propertyIdSet, Pid::PLACEMENT)) {
        loadPropertyItem(m_placement);
    }
}
