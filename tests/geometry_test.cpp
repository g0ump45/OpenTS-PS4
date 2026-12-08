/* SPDX-License-Identifier: GPL-3.0-or-later */
#undef NDEBUG
#include "rect.h"
#include <cassert>
#include <cstdio>
struct Writer {int fields[4]{};int count=0;void Serialize(int &value){fields[count++]=value;}};
int main() {
    Rect r(11,16,83,45);
    assert(r.TopLeft==Point2D(11,16));assert(r.TopRight==Point2D(93,16));
    assert(r.BottomLeft==Point2D(11,60));assert(r.BottomRight==Point2D(93,60));assert(r.IsValid);
    r.X=37;r.Y=29;assert(r.TopLeft==Point2D(37,29));
    Rect copy=r;assert(copy==r);copy+=Point2D(-3,7);assert(copy!=r);assert(copy.TopLeft==Point2D(34,36));
    copy.Set(5,9,0,8);assert(!copy.IsValid);copy.Width=2;assert(copy.IsValid);
    Writer writer;r.Serialize(writer);assert(writer.count==4);
    assert(writer.fields[0]==37&&writer.fields[1]==29&&writer.fields[2]==83&&writer.fields[3]==45);
    assert(sizeof(Rect)==16);
    Rect tactical(0,16,472,464);Point2D relative(342,226);
    Point2D frame=relative+tactical.TopLeft;
    assert(frame==Point2D(342,242));assert(frame-tactical.Top_Left()==relative);
    std::puts("PASS computed rectangle corners/validity, updates/copies, 16-byte layout, four-field serialization and 16-pixel tactical input round trip");
}
