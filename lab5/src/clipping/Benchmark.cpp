#include "Benchmark.h"
#include "SpatialIndex.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
namespace clip {
namespace {
using Clock=std::chrono::steady_clock;
double ms(Clock::time_point start){return std::chrono::duration<double,std::milli>(Clock::now()-start).count();}
}
std::vector<BenchmarkRow> runBenchmark(){
 constexpr size_t n=500000; constexpr int positions=60;
 std::vector<BenchmarkRow> result;
 for(double span:{2000.,1000.,500.,250.}){
  auto segments=generateSegments(n,span,42);
  std::vector<Rect> windows;
  for(int i=0;i<positions;++i){double x=span*.85*std::sin(i*.1),y=span*.8*std::cos(i*.13);windows.push_back({x-35,y-25,x+35,y+25});}
  double linear=0,cohen=0; Stats a,b; std::vector<size_t> expected;
  for(auto r:windows){
   size_t count=0;auto t=Clock::now();for(const auto& s:segments)if(liangBarsky(s,r,&a))++count;linear+=ms(t);expected.push_back(count);
   size_t other=0;t=Clock::now();for(const auto& s:segments)if(cohenSutherland(s,r,&b))++other;cohen+=ms(t);
   if(count!=other)throw std::runtime_error("Clipping algorithms returned different visible segment counts");
  }
  for(int depth:{0,3,5,7,9,11}){
   Quadtree index;auto t=Clock::now();index.build(segments,depth);double build=ms(t),total=0;
   std::vector<size_t> ids;std::vector<double> times;size_t candidates=0;
   for(size_t j=0;j<windows.size();++j){
    const auto r=windows[j];t=Clock::now();index.query(r,ids);size_t count=0;for(auto i:ids)if(liangBarsky(segments[i],r))++count;
    double elapsed=ms(t);if(count!=expected[j])throw std::runtime_error("Spatial index returned different visible segment counts");
    total+=elapsed;times.push_back(elapsed);candidates+=ids.size();
   }
   std::sort(times.begin(),times.end());
   result.push_back({n/(4*span*span),depth,build,linear/positions,cohen/positions,total/positions,times[56],double(candidates)/positions,a,b});
  }
 }
 return result;
}
}
