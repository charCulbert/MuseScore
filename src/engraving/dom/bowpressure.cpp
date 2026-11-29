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

#include "bowpressure.h"

#include "dummyparent.h"
#include "../editing/elementeditdata.h"

using namespace mu;
using namespace mu::engraving;

namespace mu::engraving {
// The same range as the Properties panel's Height control
static constexpr double MIN_HEIGHT = 0.1;
static constexpr double MAX_HEIGHT = 10.0;

BowPressureSegment::BowPressureSegment(BowPressure* sp)
    : LineSegment(ElementType::BOW_PRESSURE_SEGMENT, sp, ElementFlag::MOVABLE | ElementFlag::ON_STAFF)
{
}

PropertyDelegate BowPressureSegment::resolvePropertyDelegate(Pid pid) const
{
    if (pid == Pid::BOW_PRESSURE_HEIGHT) {
        return PropertyDelegate(spanner());
    }
    return LineSegment::resolvePropertyDelegate(pid);
}

// The height grip only exists on the segment that contains the apex
int BowPressureSegment::gripsCount() const
{
    return ldata()->apex ? 4 : 3;
}

std::vector<PointF> BowPressureSegment::gripsPositions(const EditData&) const
{
    std::vector<PointF> grips = LineSegment::gripsPositions();

    // The start and end grips sit on the triangle's tips, which are on the flat edge
    const PolygonF& polygon = ldata()->polygon;
    const double flatY = polygon.empty() ? 0.0 : polygon.front().y();
    grips[int(Grip::START)].ry() += flatY;
    grips[int(Grip::END)].ry() += flatY;

    // The height grip sits on the edge away from the staff, which is the one that moves as the height changes:
    // the flat edge above the staff, the apex below it. It is kept inside the segment, so it never covers the start or end grip.
    if (ldata()->apex) {
        const double width = std::max(pos2().x(), 0.0);
        const double inset = std::min(spatium(), width / 3);
        const double x = std::clamp(ldata()->apex->x(), inset, width - inset);
        const double y = bowPressure()->placeAbove() ? flatY : ldata()->apex->y();
        grips[int(Grip::APERTURE)] = PointF(x, y) + pagePos();
    }
    return grips;
}

void BowPressureSegment::startDragGrip(EditData& ed)
{
    LineSegment::startDragGrip(ed);
    ElementEditDataPtr eed = ed.getData(this);
    if (eed) {
        eed->pushProperty(Pid::BOW_PRESSURE_HEIGHT);
    }
}

void BowPressureSegment::dragGrip(EditData& ed)
{
    if (ed.curGrip == Grip::APERTURE) {
        // Dragging the grip away from the staff makes the triangle taller
        const double sign = bowPressure()->placeAbove() ? -1.0 : 1.0;
        const double newHeight = bowPressure()->bowPressureHeight().val() + sign * ed.evtDelta.y() / spatium();
        bowPressure()->setBowPressureHeight(Spatium(std::clamp(newHeight, MIN_HEIGHT, MAX_HEIGHT)));
        triggerLayout();
        return;
    }
    LineSegment::dragGrip(ed);
}

static const ElementStyle bowPressureStyle {
    { Sid::bowPressurePlacement, Pid::PLACEMENT },
    { Sid::bowPressureHeight, Pid::BOW_PRESSURE_HEIGHT },
};

static const ElementStyle bowPressureSegmentStyle {
    { Sid::bowPressureMinDistance, Pid::MIN_DISTANCE },
};

BowPressure::BowPressure(DummyParent* parent)
    : SLine(ElementType::BOW_PRESSURE, parent)
{
    initElementStyle(&bowPressureStyle);
}

LineSegment* BowPressure::createLineSegment()
{
    BowPressureSegment* seg = new BowPressureSegment(this);
    seg->setTrack(track());
    seg->setColor(lineColor());
    seg->initElementStyle(&bowPressureSegmentStyle);
    return seg;
}

Sid BowPressure::defaultPosSid() const
{
    return placeAbove() ? Sid::bowPressurePosAbove : Sid::bowPressurePosBelow;
}

PropertyValue BowPressure::getProperty(Pid propertyId) const
{
    switch (propertyId) {
    case Pid::BOW_PRESSURE_HEIGHT:
        return m_bowPressureHeight;
    default:
        return SLine::getProperty(propertyId);
    }
}

bool BowPressure::setProperty(Pid propertyId, const PropertyValue& val)
{
    switch (propertyId) {
    case Pid::BOW_PRESSURE_HEIGHT:
        m_bowPressureHeight = val.value<Spatium>();
        break;
    default:
        return SLine::setProperty(propertyId, val);
    }
    triggerLayout();
    return true;
}
}
