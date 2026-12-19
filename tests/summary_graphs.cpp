// The actual paired UGraph algorithms and sort, with synthetic strings,
// colors and points. No renderer, window or game process is needed.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
#include "lle/USort.h"

using UWideString = std::string;
using std::min;
struct GEColor {
    float r, g, b;
    GEColor(float x = 0, float y = 0, float z = 0) : r(x), g(y), b(z) {}
};
template<class T> struct U2DPoint {
    T mX, mY;
    U2DPoint(T x = 0, T y = 0) : mX(x), mY(y) {}
    T GetX() const { return mX; }
    T GetY() const { return mY; }
    bool operator==(const U2DPoint& p) const { return mX == p.mX && mY == p.mY; }
};
#define LLE_API
#define private public
#include "lle/UGraph.h"
#undef private
#include "stock.inc"
using SummaryPoint = U2DPoint<long>;
static int appendCalls, pruneCalls, combineCalls;
void sAppendNext(UGraphSeries* s, const SummaryPoint& p) { ++appendCalls; s->AddDataPoint(p); }
void sPruneNext(UGraph* g) { ++pruneCalls; g->PruneGraph(); }
void sCombineNext(UGraph* a, const UGraph* b, UGraph* out) { ++combineCalls; a->CombineGraph(*b, *out); }
#include "candidate.inc"

template<class T> void bounds(const T& a, const T& b)
{
    assert(a.GetMinX() == b.GetMinX() && a.GetMaxX() == b.GetMaxX());
    assert(a.GetMinY() == b.GetMinY() && a.GetMaxY() == b.GetMaxY());
}
void compare(const UGraph& a, const UGraph& b)
{
    bounds(a, b);
    assert(a.GetTitle() == b.GetTitle() && a.GetXLabel() == b.GetXLabel() && a.GetYLabel() == b.GetYLabel());
    assert(a.GetSeriesCount() == b.GetSeriesCount());
    for (size_t i = 0; i < a.GetSeriesCount(); ++i) {
        const auto& x = a.GetSeries(i);
        const auto& y = b.GetSeries(i);
        bounds(x, y);
        assert(x.GetColor().r == y.GetColor().r && x.GetIsEnabled() == y.GetIsEnabled());
        assert(x.mDataPoints == y.mDataPoints);
    }
}

int main()
{
    UGraphSeries sample;
    UGraph a, b, out;
    EEAppendSummaryPoint(&sample, {1, 4});
    EEPruneSummary(&a);
    EECombineSummary(&a, &b, &out);
    assert(appendCalls == 1 && pruneCalls == 1 && combineCalls == 1);
    native_summary_install();
    UGraphSeries reference = sample;
    for (SummaryPoint point : std::vector<SummaryPoint>{{3, 7}, {5, 10}, {5, -8}, {1, 9}, {6, 3}}) {
        reference.AddDataPoint(point);
        EEAppendSummaryPoint(&sample, point);
        assert(sample.mDataPoints == reference.mDataPoints);
        bounds(sample, reference);
    }
    assert(appendCalls == 3);
    a.SetTitle("score");
    a.SetXLabel("time");
    sample.SetColor({.25f, 0, 0});
    sample.SetIsEnabled(false);
    a.AddSeries(sample);
    UGraphSeries other;
    for (SummaryPoint point : std::vector<SummaryPoint>{{-2, 8}, {2, 3}, {7, -7}})
        other.AddDataPoint(point);
    b.AddSeries(other);
    a.AddSeries(UGraphSeries{});
    b.AddSeries(UGraphSeries{});
    b.AddSeries(other);
    out.AddSeries(other);
    UGraph expected = out;
    a.CombineGraph(b, expected);
    EECombineSummary(&a, &b, &out);
    compare(out, expected);
    UGraph pruned = a;
    pruned.PruneGraph();
    EEPruneSummary(&a);
    compare(a, pruned);
    assert(pruneCalls == 1 && combineCalls == 1);

    // Unordered data in the second series must delegate before the first is changed.
    std::reverse(other.mDataPoints.begin(), other.mDataPoints.end());
    a.AddSeries(other);
    expected = out;
    a.CombineGraph(b, expected);
    EECombineSummary(&a, &b, &out);
    compare(out, expected);
    pruned = a;
    pruned.PruneGraph();
    EEPruneSummary(&a);
    compare(a, pruned);
    assert(pruneCalls == 2 && combineCalls == 2);

    UGraphSeries line;
    for (int i = 0; i < 50000; ++i)
        EEAppendSummaryPoint(&line, {i, i - 10});
    UGraph big, sum;
    big.AddSeries(line);
    EEPruneSummary(&big);
    EECombineSummary(&big, &big, &sum);
    assert(sum.GetSeries(0).GetDataPointCount() == 50000 && sum.GetMaxY() == 99978 && sum.GetMinY() == -20);
    assert(appendCalls == 3 && pruneCalls == 2 && combineCalls == 2);
    std::puts("PASS post-game graph parity, fallback order, uneven and repeated times, 50000 samples");
}
