// The post-game graphs are presentation data. Keep points and vectors in
// their native types. The original mod uses retail vector fields and int x/y.
#if defined(__APPLE__)
#include <windows.h>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/U2DPoint.h"
#include "lle/GEColor.h"
#include "lle/UGraph.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

static bool sSummaryEnabled;

extern "C" void native_summary_install(void)
{
    sSummaryEnabled = true;
}

using SummaryPoint = U2DPoint<long>;
extern "C" void (*sAppendNext)(UGraphSeries*, const SummaryPoint&)
    __asm__(EE_MOD_DECORATED("", AGE_NEXT_summary_append));
extern "C" void (*sPruneNext)(UGraph*)
    __asm__(EE_MOD_DECORATED("", AGE_NEXT_summary_prune));
extern "C" void (*sCombineNext)(UGraph*, const UGraph*, UGraph*)
    __asm__(EE_MOD_DECORATED("", AGE_NEXT_summary_combine));

// over: EEAppendSummaryPoint
void EEAppendSummaryPoint(UGraphSeries* series, const SummaryPoint& point)
{
    // Equal timestamps replace the tail and can shrink the old extrema.
    auto& points = series->mDataPoints;
    if (!sSummaryEnabled || (!points.empty() && points.back().mX >= point.mX)) {
        sAppendNext(series, point);
        return;
    }
    points.push_back(point);
    const auto& added = points.back();
    if (added.mX < series->mMinX) series->mMinX = added.mX;
    if (added.mX > series->mMaxX) series->mMaxX = added.mX;
    if (added.mY < series->mMinY) series->mMinY = added.mY;
    if (added.mY > series->mMaxY) series->mMaxY = added.mY;
}

static bool orderedSeries(const UGraphSeries& series)
{
    const auto& points = series.mDataPoints;
    for (size_t i = 1; i < points.size(); ++i)
        if (points[i - 1].mX > points[i].mX)
            return false;
    return true;
}

// over: EEPruneSummary
void EEPruneSummary(UGraph* graph)
{
    // Check every line before modifying any of them. A fallback must see
    // the complete original graph, including its labels and series colors.
    if (!sSummaryEnabled || !std::all_of(graph->mSeries.begin(), graph->mSeries.end(), orderedSeries)) {
        sPruneNext(graph);
        return;
    }
    for (auto& series : graph->mSeries) {
        auto& points = series.mDataPoints;
        size_t kept = 0;
        for (const auto& point : points) {
            if (!kept || points[kept - 1].mX != point.mX)
                points[kept++] = point;
            else if (points[kept - 1].mY < point.mY)
                points[kept - 1].mY = point.mY;
        }
        points.resize(kept);
        series.RecomputeMinMaxValues();
    }
    graph->RecomputeMinMaxValues();
}

// OpenEE64's UGGetValueAt uses the last sample at or before x. Retail
// instead overwrote the selected sample with the following value.
static long summaryValue(const UGraphSeries& series, long x, size_t& cursor)
{
    const auto& points = series.mDataPoints;
    while (cursor < points.size() && points[cursor].mX <= x)
        ++cursor;
    return cursor ? points[cursor - 1].mY : 0;
}

// over: EECombineSummary
void EECombineSummary(UGraph* first, const UGraph* second, UGraph* out)
{
    const size_t count = (std::min)(first->mSeries.size(), second->mSeries.size());
    if (!sSummaryEnabled || first == out || second == out ||
        !std::all_of(first->mSeries.begin(), first->mSeries.begin() + count, orderedSeries) ||
        !std::all_of(second->mSeries.begin(), second->mSeries.begin() + count, orderedSeries)) {
        sCombineNext(first, second, out);
        return;
    }
    for (size_t i = 0; i < count; ++i) {
        const auto& a = first->mSeries[i];
        const auto& b = second->mSeries[i];
        const auto& left = a.mDataPoints;
        const auto& right = b.mDataPoints;
        size_t j = 0, k = 0;
        UGraphSeries sum;
        while (j < left.size() || k < right.size()) {
            const long x = k == right.size() || (j < left.size() && left[j].mX < right[k].mX)
                           ? left[j].mX : right[k].mX;
            const long y = summaryValue(a, x, j) + summaryValue(b, x, k);
            sum.mDataPoints.emplace_back(x, y);
        }
        sum.RecomputeMinMaxValues();
        out->AddSeries(sum);
    }
    out->RecomputeMinMaxValues();
}
#endif
