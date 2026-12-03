#include "BenchmarkDialog.h"
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QThread>
#include <QStringList>
#include <QColor>
#include <QFont>
#include <QProgressBar>
#include <algorithm>
#include <cmath>
#include <exception>
#include <stdexcept>
#include <QMessageBox>
#include <functional>
#include <utility>
namespace {
struct Series { QString name; std::vector<double> values; };
class ChartWidget final : public QWidget {
 QString title_, xTitle_, yTitle_; QStringList labels_; std::vector<Series> series_; bool bars_,log_;
 const std::vector<QColor> colors_{QColor("#2878d0"),QColor("#e18a25"),QColor("#16845b"),QColor("#825ac0"),QColor("#bf4f68"),QColor("#546779")};
 static QString tick(double v){return QString::number(v,'g',4);}
public:
 ChartWidget(QString title,QString x,QString y,QStringList labels,std::vector<Series> series,bool bars=false,bool log=false)
  :title_(std::move(title)),xTitle_(std::move(x)),yTitle_(std::move(y)),labels_(std::move(labels)),series_(std::move(series)),bars_(bars),log_(log){setMinimumSize(720,440);}
protected:
 void paintEvent(QPaintEvent*) override {
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),Qt::white);
  p.setPen(QColor("#243247"));p.setFont(QFont("Segoe UI",14,QFont::DemiBold));p.drawText(QRectF(18,12,width()-36,30),Qt::AlignCenter,title_);
  p.setFont(QFont("Segoe UI",10));p.setPen(QColor("#53657a"));p.drawText(QRectF(18,48,width()-36,24),Qt::AlignLeft,yTitle_);
  const int count=static_cast<int>(labels_.size());if(!count||series_.empty())return;
  const int cols=std::min<int>(3,series_.size()), legendRows=(int(series_.size())+cols-1)/cols;
  QRectF plot(94,83,width()-130,height()-153-legendRows*25);if(plot.width()<=0||plot.height()<=0)return;
  double maxValue=0,minValue=1e100;for(const auto& s:series_)for(double v:s.values){maxValue=std::max(maxValue,v);if(v>0)minValue=std::min(minValue,v);}
  bool useLog=log_&&maxValue>0&&minValue<1e100;
  double low=0,high=1;
  if(useLog){low=std::floor(std::log10(minValue));high=std::ceil(std::log10(maxValue));if(high<=low)high=low+1;}
  else if(maxValue>0){double step=std::pow(10.,std::floor(std::log10(maxValue/5)));double rough=maxValue/(5*step);step*=rough<=1?1:rough<=2?2:rough<=5?5:10;high=step*std::ceil(maxValue/step);}
  auto y=[&](double v){double scaled=useLog?std::log10(std::max(v,std::pow(10.,low))):v;return plot.bottom()-(scaled-low)/(high-low)*plot.height();};
  auto x=[&](int i){return bars_?plot.left()+(i+.5)*plot.width()/count:plot.left()+(count==1?.5:double(i)/(count-1))*plot.width();};
  int ticks=useLog?std::max(1,int(high-low)):5;
  for(int i=0;i<=ticks;++i){double value=low+(high-low)*i/ticks;double actual=useLog?std::pow(10.,value):value;double yy=plot.bottom()-plot.height()*i/ticks;p.setPen(QColor("#e3eaf2"));p.drawLine(QPointF(plot.left(),yy),QPointF(plot.right(),yy));p.setPen(QColor("#53657a"));p.drawText(QRectF(4,yy-10,81,20),Qt::AlignRight|Qt::AlignVCenter,tick(actual));}
  p.setPen(QColor("#90a0b3"));p.drawLine(plot.bottomLeft(),plot.bottomRight());p.drawLine(plot.bottomLeft(),plot.topLeft());
  p.setPen(QColor("#53657a"));const double labelWidth=bars_?std::min(260.,plot.width()/count):120.;for(int i=0;i<count;++i)p.drawText(QRectF(x(i)-labelWidth/2,plot.bottom()+5,labelWidth,23),Qt::AlignHCenter|Qt::AlignTop,labels_[i]);
  p.drawText(QRectF(plot.left(),plot.bottom()+30,plot.width(),24),Qt::AlignCenter,xTitle_+(useLog?QStringLiteral("  ·  Y: логарифмическая шкала"):QString()));
  const double group=plot.width()/count,barWidth=std::min(100.,group*.68/series_.size());
  for(size_t j=0;j<series_.size();++j){const auto& s=series_[j];const QColor color=colors_[j%colors_.size()];p.setPen(QPen(color,2.4));p.setBrush(color);QPainterPath path;
   for(int i=0;i<count&&i<int(s.values.size());++i){double v=s.values[i],yy=y(v);if(bars_){double bx=x(i)+(double(j)-double(series_.size())/2)*barWidth;QRectF bar(bx+2,yy,barWidth-4,plot.bottom()-yy);p.setPen(Qt::NoPen);p.drawRoundedRect(bar,3,3);p.setPen(QColor("#344861"));p.drawText(QRectF(bx-25,yy-21,barWidth+50,19),Qt::AlignCenter,tick(v));}else{QPointF pt(x(i),yy);if(i==0)path.moveTo(pt);else path.lineTo(pt);}}
   if(!bars_){p.setPen(QPen(color,2.4));p.setBrush(Qt::NoBrush);p.drawPath(path);p.setBrush(color);for(int i=0;i<count&&i<int(s.values.size());++i)p.drawEllipse(QPointF(x(i),y(s.values[i])),3.6,3.6);}
  }
  double cell=(width()-48.)/cols;for(size_t j=0;j<series_.size();++j){double lx=24+(j%cols)*cell,ly=height()-legendRows*25+int(j/cols)*25;p.setPen(QPen(colors_[j%colors_.size()],3));p.drawLine(QPointF(lx,ly+8),QPointF(lx+18,ly+8));p.setPen(QColor("#344861"));p.drawText(QRectF(lx+25,ly,cell-25,20),Qt::AlignLeft|Qt::AlignVCenter,series_[j].name);}
 }
};
}
BenchmarkDialog::BenchmarkDialog(QWidget* parent):QDialog(parent){
 setWindowTitle("ClippingLab — Бенчмарк");resize(1040,780);setMinimumSize(880,700);setWindowFlag(Qt::WindowMinMaxButtonsHint,true);
 auto* layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,16);layout->setSpacing(10);
 auto* title=new QLabel("Сравнение алгоритмов и Quadtree",this);title->setStyleSheet("font-size:20pt;font-weight:700;color:#1d3552;");layout->addWidget(title);
 message_=new QLabel("500 000 отрезков · 60 положений окна · выполняются измерения…",this);message_->setWordWrap(true);layout->addWidget(message_);
 auto* progress=new QProgressBar(this);progress->setRange(0,0);progress->setTextVisible(false);progress->setMaximumHeight(9);layout->addWidget(progress);
 tabs_=new QTabWidget(this);tabs_->setDocumentMode(true);tabs_->setStyleSheet("QTabWidget::pane {border:1px solid #dce4ee;border-radius:6px;background:white;} QTabBar::tab {background:#eaf1f8;padding:10px 12px;color:#31506f;} QTabBar::tab:selected {background:#2878d0;color:white;}");layout->addWidget(tabs_,1);tabs_->hide();
 auto* footer=new QHBoxLayout;footer->addStretch();close_=new QPushButton("Закрыть",this);close_->setEnabled(false);footer->addWidget(close_);layout->addLayout(footer);connect(close_,&QPushButton::clicked,this,&BenchmarkDialog::reject);
 worker_=QThread::create([this]{try{rows_=clip::runBenchmark();}catch(const std::exception& e){error_=QString::fromUtf8(e.what());}catch(...){error_="Неизвестная ошибка бенчмарка";}});
 connect(worker_,&QThread::finished,this,[this,progress]{worker_->wait();running_=false;progress->hide();close_->setEnabled(true);try{if(!error_.isEmpty())throw std::runtime_error(error_.toStdString());populate();tabs_->show();message_->setText("500 000 отрезков · 60 положений окна · измерения на текущем ПК. Время отсечения без отрисовки и построения индекса.");}catch(const std::exception& e){message_->setText("Ошибка измерений: "+QString::fromUtf8(e.what()));QMessageBox::warning(this,"Бенчмарк",message_->text());}});worker_->start();
}
BenchmarkDialog::~BenchmarkDialog(){if(worker_){worker_->wait();delete worker_;}}
void BenchmarkDialog::reject(){if(!running_)QDialog::reject();else message_->setText("Измерения ещё выполняются. Закрытие доступно после завершения.");}
void BenchmarkDialog::populate(){
 using Row=clip::BenchmarkRow;using Getter=std::function<double(const Row&)>;
 const std::vector<double> densities{.03125,.125,.5,2};const std::vector<int> depths{0,3,5,7,9,11};
 auto find=[&](double density,int depth)->const Row&{auto it=std::find_if(rows_.begin(),rows_.end(),[&](const Row& r){return r.density==density&&r.depth==depth;});if(it==rows_.end())throw std::runtime_error("Неполные результаты измерений");return *it;};
 const auto& base=find(.125,7);
 auto makeGroup=[&](const QString& name,const QString& description){
  auto* page=new QWidget(tabs_);auto* layout=new QVBoxLayout(page);
  auto* label=new QLabel(description,page);label->setWordWrap(true);layout->addWidget(label);
  auto* charts=new QTabWidget(page);charts->setDocumentMode(true);layout->addWidget(charts,1);
  tabs_->addTab(page,name);return charts;
 };
 auto* algorithms=makeGroup("Сравнение алгоритмов","Лианга–Барски и Сазерленда–Коэна: одинаковые данные, без Quadtree.");
 auto* tree=makeGroup("Quadtree","Исследование пространственного индекса с алгоритмом Лианга–Барски.");
 algorithms->addTab(new ChartWidget("Среднее время отсечения при плотности 0,125","Алгоритм","Время, мс",{"Лианга–Барски","Сазерленда–Коэна"},{{"Среднее время",{base.linearMs,base.cohenMs}}},true),"Время");
 algorithms->addTab(new ChartWidget("Арифметические операции за 60 положений окна (ρ = 0,125)","Операция","Количество операций",{"Умножения","Деления"},{{"Лианга–Барски",{double(base.liangOps.mul),double(base.liangOps.div)}},{"Сазерленда–Коэна",{double(base.cohenOps.mul),double(base.cohenOps.div)}}},true),"Операции");
 tree->addTab(new ChartWidget("Лианга–Барски: с индексом и без него (ρ = 0,125)","Способ поиска","Среднее время, мс",{"Без индекса","Quadtree (глубина 7)"},{{"Среднее время",{base.linearMs,base.indexMs}}},true),"Ускорение");
 QStringList depthLabels,densityLabels;for(int d:depths)depthLabels<<QString::number(d);for(double d:densities)densityLabels<<QString::number(d,'g',5);
 auto byDepth=[&](Getter get){std::vector<Series> series;for(double density:densities){Series s{QString("ρ = %1").arg(density),{}};for(int d:depths)s.values.push_back(get(find(density,d)));series.push_back(std::move(s));}return series;};
 auto byDensity=[&](Getter get){std::vector<Series> series;for(int d:depths){Series s{QString("Глубина %1").arg(d),{}};for(double density:densities)s.values.push_back(get(find(density,d)));series.push_back(std::move(s));}return series;};
 tree->addTab(new ChartWidget("Влияние глубины Quadtree на время отсечения","Максимальная глубина","Среднее время, мс",depthLabels,byDepth([](const Row& r){return r.indexMs;}),false,true),"Глубина");
 tree->addTab(new ChartWidget("Влияние плотности данных на время отсечения","Плотность, отрезков / ед²","Среднее время, мс",densityLabels,byDensity([](const Row& r){return r.indexMs;}),false,true),"Плотность");
 tree->addTab(new ChartWidget("Затраты на построение пространственного индекса","Максимальная глубина","Время построения, мс",depthLabels,byDepth([](const Row& r){return r.buildMs;})),"Построение");
 tree->addTab(new ChartWidget("95-й процентиль времени отсечения","Максимальная глубина","Время p95, мс",depthLabels,byDepth([](const Row& r){return r.p95Ms;}),false,true),"p95");
}
