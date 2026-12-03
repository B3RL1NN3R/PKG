#include "Scene.h"
#include <sstream>
#include <stdexcept>
#include <cmath>
namespace clip {
static std::string token(std::istream& in){std::string t;if(!(in>>t))throw std::runtime_error("Неожиданный конец файла");return t;}
static size_t count(std::string t,size_t max){size_t pos=0;long long n=0;try{n=std::stoll(t,&pos);}catch(const std::exception&){throw std::runtime_error("Ожидалось целое положительное количество элементов");}if(pos!=t.size()||n<1||static_cast<unsigned long long>(n)>max)throw std::runtime_error("Некорректное количество элементов");return static_cast<size_t>(n);}
static double number(std::istream& in){auto t=token(in);size_t pos=0;double x=0;try{x=std::stod(t,&pos);}catch(const std::exception&){throw std::runtime_error("Ожидалась числовая координата (десятичный разделитель — точка)");}if(pos!=t.size()||!std::isfinite(x)||std::abs(x)>1e8)throw std::runtime_error("Некорректная координата (допустимо ±100000000)");return x;}
static Point point(std::istream& in){return {number(in),number(in)};}
static void validatePolygon(const Polygon& p){
 if(p.size()<3)throw std::runtime_error("Нужно минимум три вершины");
 for(size_t i=0;i<p.size();++i)if(near(p[i],p[(i+1)%p.size()]))throw std::runtime_error("Соседние вершины совпадают");
 auto a=p[0],b=p[1];double dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);bool noncollinear=false;
 for(auto q:p)if(std::abs(dx*(q.y-a.y)-dy*(q.x-a.x))/len>eps){noncollinear=true;break;}
 if(!noncollinear)throw std::runtime_error("Все вершины лежат на одной прямой");
}
Polygon readVertices(std::istream& in){Polygon p;while(in>>std::ws&&!in.eof()){if(p.size()>=1000)throw std::runtime_error("Слишком много вершин");p.push_back(point(in));}if(p.size()>1&&near(p.front(),p.back()))p.pop_back();validatePolygon(p);return p;}
static Polygon polygon(std::istream& in){auto n=count(token(in),1000);Polygon p;for(size_t i=0;i<n;++i)p.push_back(point(in));if(p.size()>1&&near(p.front(),p.back()))p.pop_back();validatePolygon(p);return p;}
static Rect rectangle(std::istream& in){Rect r{number(in),number(in),number(in),number(in)};if(!valid(r))throw std::runtime_error("Некорректное прямоугольное окно");return r;}
Scene readScene(std::istream& source){std::string line,all;while(std::getline(source,line)){auto hash=line.find('#');all+=line.substr(0,hash)+"\n";}std::istringstream in(all);Scene s;auto t=token(in);bool legacy=t!="SEGMENTS"&&t!="POLYGONS"&&t!="REGIONS";while(true){if(t=="SEGMENTS"||legacy){if(!s.segments.empty())throw std::runtime_error("Повторный блок SEGMENTS");auto n=count(legacy?t:token(in),2000000);s.segments.reserve(n);for(size_t i=0;i<n;++i)s.segments.push_back({point(in),point(in)});if(legacy){if(in>>std::ws&&!in.eof())s.suggestedRect=rectangle(in);break;}}else if(t=="POLYGONS"){if(!s.polygons.empty())throw std::runtime_error("Повторный блок POLYGONS");auto n=count(token(in),10000);for(size_t i=0;i<n;++i)s.polygons.push_back(polygon(in));}else if(t=="REGIONS"){if(!s.regions.empty())throw std::runtime_error("Повторный блок REGIONS");auto n=count(token(in),10000);for(size_t i=0;i<n;++i){Region r;auto k=count(token(in),1000);for(size_t j=0;j<k;++j)r.push_back(polygon(in));s.regions.push_back(std::move(r));}}else if(t=="RECT"){if(s.suggestedRect)throw std::runtime_error("Повторный RECT");s.suggestedRect=rectangle(in);}else if(t=="CLIP_POLYGON"){if(s.suggestedPolygon)throw std::runtime_error("Повторный CLIP_POLYGON");s.suggestedPolygon=polygon(in);}else throw std::runtime_error("Неизвестный блок: "+t);if(!(in>>t))break;}
 if(in>>t)throw std::runtime_error("Лишние данные в файле");
 if(s.segments.empty()&&s.polygons.empty()&&s.regions.empty())throw std::runtime_error("Нет исходных фигур");
 return s;}
}
