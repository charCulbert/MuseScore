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

#include <gtest/gtest.h>

#include "engraving/dom/bowpressure.h"
#include "engraving/dom/excerpt.h"
#include "engraving/dom/factory.h"
#include "engraving/dom/layoutbreak.h"
#include "engraving/dom/linkedobjects.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/measure.h"
#include "engraving/dom/staff.h"
#include "engraving/editing/transaction/transaction.h"

#include "utils/scorerw.h"
#include "utils/testutils.h"

using namespace mu::engraving;

// The tests reuse linked-hairpin-range.mscx from here: one staff, three measures of rests, no lines
static const String SPANNERS_DATA_DIR(u"spanners_data/");

namespace {
BowPressure* addBowPressure(MasterScore* score, Fraction ticks)
{
    BowPressure* bowPressure = Factory::createBowPressure(score->dummy());
    bowPressure->setTrack(0);
    bowPressure->setTrack2(0);
    bowPressure->setTick(Fraction(0, 1));
    bowPressure->setTicks(ticks);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        score->undoAddElement(bowPressure);
    });
    return bowPressure;
}

void addLineBreakAfterFirstMeasure(MasterScore* score)
{
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        LayoutBreak* lineBreak = Factory::createLayoutBreak(score->firstMeasure());
        lineBreak->setLayoutBreakType(LayoutBreakType::LINE);
        lineBreak->setTrack(0);
        score->undoAddElement(lineBreak);
    });
}
}

class Engraving_BowPressureTests : public ::testing::Test
{
};

TEST_F(Engraving_BowPressureTests, layoutDataStoresTriangle)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));

    ASSERT_EQ(bowPressure->spannerSegments().size(), 1u);
    const BowPressureSegment* segment = toBowPressureSegment(bowPressure->frontSegment());
    const PolygonF& polygon = segment->ldata()->polygon;
    const double width = segment->pos2().x();
    const double height = bowPressure->bowPressureHeight().val() * segment->spatium();

    // The top edge is flat and both ends taper to zero; the apex points down, halfway along
    ASSERT_EQ(polygon.size(), 5u);
    EXPECT_DOUBLE_EQ(polygon.at(0).y(), -height);
    EXPECT_DOUBLE_EQ(polygon.at(1).y(), -height);
    EXPECT_DOUBLE_EQ(polygon.at(2).y(), -height);
    EXPECT_DOUBLE_EQ(polygon.at(3).x(), width / 2);
    EXPECT_DOUBLE_EQ(polygon.at(3).y(), 0.0);
    EXPECT_DOUBLE_EQ(polygon.at(4).y(), -height);
}

TEST_F(Engraving_BowPressureTests, layoutDataContinuesTriangleAcrossSystemBreak)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    addLineBreakAfterFirstMeasure(score.get());
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(3, 1));

    // The break is a third of the way through, so the apex is in the second system
    ASSERT_EQ(bowPressure->spannerSegments().size(), 2u);
    const PolygonF& first = toBowPressureSegment(bowPressure->spannerSegments().at(0))->ldata()->polygon;
    const PolygonF& second = toBowPressureSegment(bowPressure->spannerSegments().at(1))->ldata()->polygon;
    ASSERT_EQ(first.size(), 4u);
    ASSERT_EQ(second.size(), 5u);

    const double height = bowPressure->bowPressureHeight().val() * bowPressure->spatium();
    EXPECT_DOUBLE_EQ(first.at(3).y(), -height);
    EXPECT_NEAR(first.at(2).y(), -height / 3, 1e-9);
    EXPECT_NEAR(second.at(4).y(), first.at(2).y(), 1e-9);
    EXPECT_DOUBLE_EQ(second.at(3).y(), 0.0);
    EXPECT_DOUBLE_EQ(second.at(2).y(), -height);
}

TEST_F(Engraving_BowPressureTests, apexOnSystemBreakBelongsToLaterSegment)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    addLineBreakAfterFirstMeasure(score.get());
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));

    // The break is halfway through, exactly at the apex: only the second system has the height grip
    ASSERT_EQ(bowPressure->spannerSegments().size(), 2u);
    const BowPressureSegment* first = toBowPressureSegment(bowPressure->spannerSegments().at(0));
    const BowPressureSegment* second = toBowPressureSegment(bowPressure->spannerSegments().at(1));
    EXPECT_FALSE(first->ldata()->apex);
    EXPECT_EQ(first->gripsCount(), 3);
    EXPECT_EQ(second->gripsCount(), 4);
    ASSERT_TRUE(second->ldata()->apex);
    EXPECT_DOUBLE_EQ(second->ldata()->apex->x(), 0.0);
    EXPECT_EQ(second->ldata()->polygon.size(), 4u);

    // The apex is at the start of the second segment, but its grip stays clear of the start grip
    const std::vector<PointF> grips = second->gripsPositions();
    EXPECT_GT(grips.at(int(Grip::APERTURE)).x(), grips.at(int(Grip::START)).x());
}

TEST_F(Engraving_BowPressureTests, placedBelowKeepsFlatEdgeOnTop)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        bowPressure->undoChangeProperty(Pid::PLACEMENT, PlacementV::BELOW);
    });

    // Below the staff the triangle isn't mirrored: the flat edge stays on top and the apex points down, away from the staff.
    // The height grip sits on the apex, the edge that moves as the height changes.
    const BowPressureSegment* segment = toBowPressureSegment(bowPressure->frontSegment());
    const double height = bowPressure->bowPressureHeight().val() * segment->spatium();
    ASSERT_TRUE(segment->ldata()->apex);
    EXPECT_DOUBLE_EQ(segment->ldata()->polygon.front().y(), 0.0);
    EXPECT_DOUBLE_EQ(segment->ldata()->apex->y(), height);
    const std::vector<PointF> grips = segment->gripsPositions();
    EXPECT_DOUBLE_EQ(grips.at(int(Grip::START)).y(), segment->pagePos().y());
    EXPECT_DOUBLE_EQ(grips.at(int(Grip::APERTURE)).y(), segment->pagePos().y() + height);
}

TEST_F(Engraving_BowPressureTests, dragGripChangesHeight)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));
    BowPressureSegment* segment = toBowPressureSegment(bowPressure->frontSegment());
    const double sp = segment->spatium();
    auto drag = [&](double dy) {
        EditData ed(nullptr);
        ed.curGrip = Grip::APERTURE;
        ed.evtDelta = PointF(0.0, dy);
        segment->dragGrip(ed);
    };

    // Above the staff, dragging up makes the triangle taller
    bowPressure->setBowPressureHeight(Spatium(2.0));
    drag(-sp);
    EXPECT_DOUBLE_EQ(bowPressure->bowPressureHeight().val(), 3.0);

    // Below the staff, dragging down does
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        bowPressure->undoChangeProperty(Pid::PLACEMENT, PlacementV::BELOW);
    });
    segment = toBowPressureSegment(bowPressure->frontSegment());
    drag(sp);
    EXPECT_DOUBLE_EQ(bowPressure->bowPressureHeight().val(), 4.0);

    // The height stays between 0.1sp and 10sp
    drag(100 * sp);
    EXPECT_DOUBLE_EQ(bowPressure->bowPressureHeight().val(), 10.0);
    drag(-100 * sp);
    EXPECT_DOUBLE_EQ(bowPressure->bowPressureHeight().val(), 0.1);
}

TEST_F(Engraving_BowPressureTests, heightChangeResizesTriangle)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));
    const double defaultHeight = bowPressure->bowPressureHeight().val() * bowPressure->spatium();

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        bowPressure->undoChangeProperty(Pid::BOW_PRESSURE_HEIGHT, Spatium(4.0));
    });
    const BowPressureSegment* segment = toBowPressureSegment(bowPressure->frontSegment());
    ASSERT_TRUE(segment->ldata()->apex);
    EXPECT_DOUBLE_EQ(segment->ldata()->polygon.front().y(), -4.0 * segment->spatium());
    EXPECT_DOUBLE_EQ(segment->ldata()->apex->y(), 0.0);

    score->undoRedo(true, nullptr);
    segment = toBowPressureSegment(bowPressure->frontSegment());
    ASSERT_TRUE(segment->ldata()->apex);
    EXPECT_DOUBLE_EQ(segment->ldata()->polygon.front().y(), -defaultHeight);
    EXPECT_DOUBLE_EQ(segment->ldata()->apex->y(), 0.0);
}

TEST_F(Engraving_BowPressureTests, rangeDeleteShortensBowPressure)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(2, 1));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        score->select(score->firstMeasure(), SelectType::SINGLE, 0);
        score->cmdDeleteSelection();
    });
    ASSERT_EQ(score->spannerMap().map().size(), 1u);
    EXPECT_EQ(bowPressure->tick(), Fraction(1, 1));
    EXPECT_EQ(bowPressure->ticks(), Fraction(1, 1));

    score->undoRedo(true, nullptr);
    EXPECT_EQ(bowPressure->tick(), Fraction(0, 1));
    EXPECT_EQ(bowPressure->ticks(), Fraction(2, 1));
}

TEST_F(Engraving_BowPressureTests, addedToLinkedStaffPropagatesHeight)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        Staff* staff = score->staff(0);
        Staff* linkedStaff = Factory::createStaff(staff->part());
        linkedStaff->initFromStaffType(staff->staffType(Fraction(0, 1)));
        score->undoInsertStaff(linkedStaff, 1, false);
        Excerpt::cloneStaff(staff, linkedStaff);
    });

    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(1, 1));
    ASSERT_EQ(score->spannerMap().map().size(), 2u);
    ASSERT_TRUE(bowPressure->links());
    ASSERT_EQ(bowPressure->links()->size(), 2u);

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        bowPressure->undoChangeProperty(Pid::BOW_PRESSURE_HEIGHT, Spatium(2.5));
    });
    for (EngravingObject* linked : *bowPressure->links()) {
        EXPECT_EQ(toBowPressure(linked)->bowPressureHeight(), Spatium(2.5));
    }
}

TEST_F(Engraving_BowPressureTests, partHeightChangeStaysInPart)
{
    std::unique_ptr<MasterScore> score(ScoreRW::readScore(SPANNERS_DATA_DIR + u"linked-hairpin-range.mscx"));
    ASSERT_TRUE(score);
    BowPressure* bowPressure = addBowPressure(score.get(), Fraction(1, 1));
    TestUtils::createPart(score.get());
    ASSERT_TRUE(bowPressure->links());
    ASSERT_EQ(bowPressure->links()->size(), 2u);
    BowPressure* partBowPressure = toBowPressure(bowPressure->links()->front() == bowPressure
                                                 ? bowPressure->links()->back() : bowPressure->links()->front());
    ASSERT_NE(partBowPressure->score(), score.get());

    // A change in the score reaches the part, a change in the part stays there
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        bowPressure->undoChangeProperty(Pid::BOW_PRESSURE_HEIGHT, Spatium(2.5));
    });
    EXPECT_EQ(partBowPressure->bowPressureHeight(), Spatium(2.5));

    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving bow pressure tests"), [&](Transaction&) {
        partBowPressure->undoChangeProperty(Pid::BOW_PRESSURE_HEIGHT, Spatium(4.0));
    });
    EXPECT_EQ(partBowPressure->bowPressureHeight(), Spatium(4.0));
    EXPECT_EQ(bowPressure->bowPressureHeight(), Spatium(2.5));
}
