#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryCheckpoint.h"
#include <cassert>
#include <climits>
#include <map>
#include <string>

int main(){
    using namespace InventoryCheckpoint;
    std::map<std::string,int> stock;
    auto lookup=[&](const char* id)->const int*{
        auto it=stock.find(id);return it==stock.end()?nullptr:&it->second;
    };
    auto emit=[&](const char* id,int value){stock[id]=value;};
    const Opening oldOpening{8,1}, captured{0,2};
    assert(Resolve(OpeningIds,stock.size(),lookup,oldOpening)==oldOpening);
    Write(OpeningIds,captured,emit);
    assert(Resolve(OpeningIds,stock.size(),lookup,oldOpening)==captured);
    assert(Matches(OpeningIds,stock.size(),lookup,captured));
    assert(!Matches(OpeningIds,stock.size(),lookup,oldOpening));
    stock.erase("RATION");stock["UNKNOWN"]=2;
    assert(Resolve(OpeningIds,stock.size(),lookup,oldOpening)==oldOpening);
    stock.erase("UNKNOWN");stock["RATION"]=-1;
    assert(!Matches(OpeningIds,stock.size(),lookup,captured));
    assert(Resolve(OpeningIds,stock.size(),lookup,oldOpening)==oldOpening);
    stock.clear();
    const Field legacy{8,1,2,0,0,0}, live{0,0,0,19,INT_MAX,4};
    Write(FieldIds,live,emit);
    assert(Resolve(FieldIds,stock.size(),lookup,legacy)==live);
    assert(Matches(FieldIds,stock.size(),lookup,live));
    assert(Resolve(OpeningIds,stock.size(),lookup,oldOpening)==oldOpening);
    stock["CARD8"]=1;
    assert(Resolve(FieldIds,stock.size(),lookup,legacy)==legacy);
    stock.erase("CARD8");stock.erase("MINE");
    Field unchanged=legacy;
    assert(!Read(FieldIds,stock.size(),lookup,unchanged)&&unchanged==legacy);
    Write(FieldIds,live,emit);
    stock["MINE"]=-5;
    assert(Resolve(FieldIds,stock.size(),lookup,legacy)==legacy);
}
