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

#pragma once

#include <optional>

#include "line.h"

namespace mu::engraving {
class BowPressure;

class BowPressureSegment final : public LineSegment
{
    OBJECT_ALLOCATOR(engraving, BowPressureSegment)
    DECLARE_CLASSOF(ElementType::BOW_PRESSURE_SEGMENT)

public:
    BowPressureSegment(BowPressure* sp);

    BowPressureSegment* clone() const override { return new BowPressureSegment(*this); }

    BowPressure* bowPressure() const { return toBowPressure(spanner()); }

    PropertyDelegate resolvePropertyDelegate(Pid) const override;

    int gripsCount() const override;
    std::vector<PointF> gripsPositions(const EditData& = EditData()) const override;
    void startDragGrip(EditData&) override;
    void dragGrip(EditData&) override;

    struct LayoutData : public LineSegment::LayoutData {
        PolygonF polygon;
        std::optional<PointF> apex; // Only on the segment that contains the apex, relative to pos()
    };
    DECLARE_LAYOUTDATA_METHODS(BowPressureSegment)
};

/// Bow pressure triangle; its thickness indicates the amount of bow pressure.
class BowPressure final : public SLine
{
    OBJECT_ALLOCATOR(engraving, BowPressure)
    DECLARE_CLASSOF(ElementType::BOW_PRESSURE)

public:
    BowPressure(DummyParent* parent);

    BowPressure* clone() const override { return new BowPressure(*this); }
    void setOwnershipParent(EngravingObject*) = delete;

    Anchor anchor() const override { return Anchor::SEGMENT; }

    LineSegment* createLineSegment() override;

    Spatium bowPressureHeight() const { return m_bowPressureHeight; }
    void setBowPressureHeight(Spatium val) { m_bowPressureHeight = val; }

    PropertyValue getProperty(Pid propertyId) const override;
    bool setProperty(Pid propertyId, const PropertyValue&) override;

protected:
    Sid defaultPosSid() const override;

private:
    Spatium m_bowPressureHeight;
};
} // namespace mu::engraving
