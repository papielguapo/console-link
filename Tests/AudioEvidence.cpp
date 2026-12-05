#include "PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <chrono>
#include <complex>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
using Processor = ConsoleLinkAudioProcessor;
using Complex = std::complex<float>;
constexpr double pi = juce::MathConstants<double>::pi;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
void set(Processor& p, const char* id, float v)
{
    auto* a = p.apvts.getParameter(id); require(a != nullptr, id);
    a->setValueNotifyingHost(a->convertTo0to1(v));
}
void run(Processor& p, juce::AudioBuffer<float>& b) { juce::MidiBuffer midi; p.processBlock(b, midi); }
double db(double x) { return 20 * std::log10(std::max(1e-20, x)); }

// Frozen reproduction of 1.1.0 Tolerance for comparison only. Not production DSP.
struct LegacyVoice {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0,ap=0,ax=0,ay=0,gain=1;
    LegacyVoice(int seedId, double rate, double amount)
    {
        uint32_t seed=0xC01E1234u ^ (static_cast<uint32_t>(seedId)*0x9E3779B9u);
        const auto uniform=[&]() { seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return static_cast<double>(seed>>8)/16777215.0; };
        const double gd=-0.2+0.4*uniform(), eq=-0.3+0.6*uniform();
        const double hz=4000+2000*uniform(), ahz=800+1700*uniform();
        const double t=amount/100, w=2*pi*hz/rate, alpha=std::sin(w), a=std::pow(10.0,eq*t/40), den=1+alpha/a;
        b0=(1+alpha*a)/den;b1=-2*std::cos(w)/den;a1=b1;b2=(1-alpha*a)/den;a2=(1-alpha/a)/den;
        gain=std::pow(10.0,gd*t/20);
        const double delay=(t<=1?t*t:1+0.35*(t-1))/std::tan(pi*ahz/rate);
        ap=(1-delay)/(1+delay);
    }
    float tick(float x)
    {
        const double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;
        const double out=ap*y+ax-ap*ay;ax=y;ay=out;return static_cast<float>(out*gain);
    }
};
struct DC {
    float b=1,a=0,x=0,y=0;
    explicit DC(double rate) { const double t=std::tan(pi*10/rate);b=static_cast<float>(1/(1+t));a=static_cast<float>((t-1)/(t+1)); }
    float tick(float v) { const float o=b*(v-x)-a*y;x=v;y=o;return o; }
};

void spectral(const std::filesystem::path& out)
{
    constexpr int size=32768, order=15;
    juce::dsp::FFT fft(order);
    std::vector<Complex> input(size), left(size), right(size);
    std::ofstream csv(out/"mono-phase.csv");
    csv<<"rate,tolerance,id,max_lr_phase_deg,worst_phase_only_mono_loss_db,max_response_deviation_db,legacy_worst_phase_only_mono_loss_db\n";
    double worstNew=0,worstOld=0,maxPhase=0,maxGain=0;
    for (double rate : {44100.0,48000.0,96000.0}) for (int amount : {41,100,200}) for (int id=1;id<=32;++id)
    {
        Processor p;set(p,"channelId",static_cast<float>(id));set(p,"lrLink",0);set(p,"tolerance",static_cast<float>(amount));
        p.prepareToPlay(rate,256);
        juce::AudioBuffer<float> buffer(2,256);
        std::vector<float> l(size),r(size),ol(size),orr(size);
        LegacyVoice legacyL(id,rate,amount),legacyR(id+32,rate,amount); DC dcL(rate),dcR(rate);
        for (int block=0;block<size/256;++block)
        {
            buffer.clear();if(block==0){buffer.setSample(0,0,0.1f);buffer.setSample(1,0,0.1f);}
            run(p,buffer);
            for(int n=0;n<256;++n)
            {
                const int index=block*256+n;
                l[index]=buffer.getSample(0,n);r[index]=buffer.getSample(1,n);
                const float impulse=index==0?0.1f:0;
                ol[index]=legacyL.tick(dcL.tick(impulse));orr[index]=legacyR.tick(dcR.tick(impulse));
            }
        }
        for(int n=0;n<size;++n) input[n]={l[n],0};fft.perform(input.data(),left.data(),false);
        for(int n=0;n<size;++n) input[n]={r[n],0};fft.perform(input.data(),right.data(),false);
        double phase=0,loss=0,gain=0;
        const double t=std::tan(pi*10/rate),hpB=1/(1+t),hpA=(t-1)/(t+1);
        for(int k=1;k<size/2;++k)
        {
            const double hz=rate*k/size;if(hz<20 || hz>20000) continue;
            const std::complex<double> hl=left[k],hr=right[k],z=std::polar(1.0,-2*pi*k/size);
            const double reference=0.1*std::abs(hpB*(1.0-z)/(1.0+hpA*z));
            phase=std::max(phase,std::abs(std::arg(hl*std::conj(hr)))*180/pi);
            loss=std::min(loss,db(std::abs(hl+hr)/(std::abs(hl)+std::abs(hr))));
            gain=std::max({gain,std::abs(db(std::abs(hl)/reference)),std::abs(db(std::abs(hr)/reference))});
        }
        for(int n=0;n<size;++n) input[n]={ol[n],0};fft.perform(input.data(),left.data(),false);
        for(int n=0;n<size;++n) input[n]={orr[n],0};fft.perform(input.data(),right.data(),false);
        double oldLoss=0;
        for(int k=1;k<size/2;++k)
        {
            const double hz=rate*k/size;if(hz<20 || hz>20000) continue;
            const std::complex<double> hl=left[k],hr=right[k];
            oldLoss=std::min(oldLoss,db(std::abs(hl+hr)/(std::abs(hl)+std::abs(hr))));
        }
        csv<<rate<<','<<amount<<','<<id<<','<<phase<<','<<loss<<','<<gain<<','<<oldLoss<<'\n';
        worstNew=std::min(worstNew,loss);worstOld=std::min(worstOld,oldLoss);maxPhase=std::max(maxPhase,phase);maxGain=std::max(maxGain,gain);
    }
    std::cout<<"SPECTRAL: new mono loss "<<worstNew<<" dB; legacy "<<worstOld<<" dB; max L/R phase "<<maxPhase<<" deg; max magnitude deviation "<<maxGain<<" dB"<<std::endl;
    require(worstNew>-0.01 && maxPhase<5 && maxGain<0.9,"minimum-phase tolerance bounds");
}

void statesAndMeter(const std::filesystem::path& out)
{
    Processor original;set(original,"channelId",19);set(original,"lrLink",0);set(original,"tolerance",200);
    juce::MemoryBlock state;original.getStateInformation(state);
    constexpr int count=32768;
    const auto render=[&](int size,bool offline) {
        Processor p;p.setNonRealtime(offline);p.setStateInformation(state.getData(),static_cast<int>(state.getSize()));p.prepareToPlay(48000,size);
        std::vector<float> output(count*2);
        for(int pos=0;pos<count;pos+=size)
        {
            const int n=std::min(size,count-pos);juce::AudioBuffer<float> b(2,n);
            for(int c=0;c<2;++c)for(int j=0;j<n;++j)b.setSample(c,j,0.1f*static_cast<float>(std::sin(2*pi*(c==0?113:997)*(pos+j)/48000)));
            run(p,b);for(int c=0;c<2;++c)for(int j=0;j<n;++j)output[static_cast<size_t>(2*(pos+j)+c)]=b.getSample(c,j);
        }
        return output;
    };
    const auto reference=render(256,false);double error=0;
    for(int size:{1,17,64,1024,8192})for(bool offline:{false,true})
    { const auto actual=render(size,offline);for(size_t i=0;i<actual.size();++i)error=std::max(error,std::abs(static_cast<double>(actual[i])-reference[i])); }
    require(error<1e-7,"state/render/block-size invariance");
    std::ofstream csv(out/"heat-meter.csv");csv<<"drive,input_dbfs,activity_normalized\n";
    double maximum=0;
    for(float drive:{0.0f,2.0f,4.0f,8.0f})for(float level:{-48.0f,-30.0f,-18.0f,-6.0f})
    {
        flheat::NativeHeat heat;heat.prepare(48000);float activity=0;
        for(int block=0;block<100;++block)
        {
            heat.beginBlock(drive,0,false);
            for(int n=0;n<256;++n)
            {heat.beginSample();const float x=juce::Decibels::decibelsToGain(level)*static_cast<float>(std::sin(2*pi*1000*(block*256+n)/48000));(void)heat.tick(0,x);(void)heat.tick(1,x);}
            activity=heat.activity();
        }
        require(std::isfinite(activity) && activity>=0 && activity<=1,"meter finite bounds");
        if(drive==0)require(activity==0,"clean gain/zero Drive does not light density");
        csv<<drive<<','<<level<<','<<activity<<'\n';maximum=std::max(maximum,static_cast<double>(activity));
    }
    require(maximum<0.99,"HEAT meter no early full-scale saturation in sweep");
    std::cout<<"STATE/METER: offline/block-size max error "<<error<<"; max meter "<<maximum<<std::endl;
}

void benchmark(const std::filesystem::path& out)
{
    std::ofstream csv(out/"cpu.csv");csv<<"rate,block_size,channels,heat_drive,serial_callback_cpu_percent,p99_callback_ms,max_callback_ms,callback_budget_ms\n";
    for(double rate:{44100.0,48000.0,96000.0})for(int size:{64,256,1024})for(int tracks:{32,64})for(float drive:{0.0f,4.0f})
    {
        std::vector<std::unique_ptr<Processor>> masters,channels;
        for(int g=0;g<tracks/32;++g)
        {auto p=std::make_unique<Processor>();set(*p,"mode",1);set(*p,"vcaGroup",static_cast<float>(g+1));set(*p,"heatDrive",drive);p->prepareToPlay(rate,size);masters.push_back(std::move(p));}
        for(int i=0;i<tracks;++i)
        {auto p=std::make_unique<Processor>();set(*p,"channelId",static_cast<float>(i%32+1));set(*p,"vcaGroup",static_cast<float>(i/32+1));p->prepareToPlay(rate,size);channels.push_back(std::move(p));}
        juce::AudioBuffer<float> source(2,size),track(2,size),sum(2,size);
        for(int c=0;c<2;++c)for(int n=0;n<size;++n)source.setSample(c,n,0.1f*static_cast<float>(std::sin(n*0.13+c*0.1)));
        std::vector<double> times;const int blocks=static_cast<int>(rate/size);times.reserve(static_cast<size_t>(blocks));
        const auto callback=[&]() {
            for(size_t group=0;group<masters.size();++group)
            {
                sum.clear();
                for(int i=0;i<32;++i)
                {track.copyFrom(0,0,source,0,0,size);track.copyFrom(1,0,source,1,0,size);run(*channels[group*32+static_cast<size_t>(i)],track);sum.addFrom(0,0,track,0,0,size,1.0f/32);sum.addFrom(1,0,track,1,0,size,1.0f/32);}
                run(*masters[group],sum);
            }
        };
        for(int i=0;i<100;++i)callback();
        double total=0;
        for(int i=0;i<blocks;++i)
        {
            const auto start=std::chrono::steady_clock::now();callback();
            const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            times.push_back(ms);total+=ms;
        }
        std::sort(times.begin(),times.end());
        const double budget=1000.0*size/rate;
        csv<<rate<<','<<size<<','<<tracks<<','<<drive<<','<<100*total/(blocks*budget)<<','<<times[static_cast<size_t>(times.size()*0.99)]<<','<<times.back()<<','<<budget<<'\n';csv.flush();
    }
    std::cout<<"CPU: 36 configurations finished; single serial chain including buffer copies/summing; wall-clock, not DAW CPU"<<std::endl;
}

void listening(const std::filesystem::path& inputPath,const std::filesystem::path& outputPath)
{
    constexpr int tracks=32,rate=48000,size=256;
    std::vector<std::vector<float>> stems;
    size_t frames=0;
    for(int i=0;i<tracks;++i)
    {
        std::ifstream stream(inputPath/(std::to_string(i)+".f32"),std::ios::binary|std::ios::ate);require(stream.good(),"missing synthetic stem");
        const auto bytes=static_cast<size_t>(stream.tellg());stream.seekg(0);
        stems.emplace_back(bytes/sizeof(float));stream.read(reinterpret_cast<char*>(stems.back().data()),static_cast<std::streamsize>(bytes));frames=stems.back().size()/2;
    }
    for(int mode=0;mode<4;++mode)
    {
        Processor master;set(master,"mode",1);set(master,"vcaGroup",1);set(master,"globalTolerance",mode==0?0.0f:100.0f);set(master,"heatDrive",mode==2?2.0f:0.0f);master.prepareToPlay(rate,size);
        std::vector<std::unique_ptr<Processor>> channels;
        std::vector<LegacyVoice> legacy;std::vector<DC> dc;
        for(int i=0;i<tracks;++i)
        {
            auto p=std::make_unique<Processor>();set(*p,"channelId",static_cast<float>(i+1));set(*p,"vcaGroup",1);set(*p,"lrLink",0);p->prepareToPlay(rate,size);channels.push_back(std::move(p));
            legacy.emplace_back(i+1,rate,100);legacy.emplace_back(i+33,rate,100);dc.emplace_back(rate);dc.emplace_back(rate);
        }
        const char* names[]={"reference","tolerance","heat","legacy"};
        std::ofstream stream(outputPath/(std::string(names[mode])+".f32"),std::ios::binary);
        for(size_t pos=0;pos<frames;pos+=size)
        {
            const int count=static_cast<int>(std::min(static_cast<size_t>(size),frames-pos));
            juce::AudioBuffer<float> track(2,count),sum(2,count);sum.clear();
            for(int i=0;i<tracks;++i)
            {
                for(int c=0;c<2;++c)for(int n=0;n<count;++n)
                {
                    float x=stems[static_cast<size_t>(i)][2*(pos+static_cast<size_t>(n))+static_cast<size_t>(c)];
                    if(mode==3)x=legacy[static_cast<size_t>(2*i+c)].tick(dc[static_cast<size_t>(2*i+c)].tick(x));
                    track.setSample(c,n,x);
                }
                if(mode!=3)run(*channels[static_cast<size_t>(i)],track);
                sum.addFrom(0,0,track,0,0,count);sum.addFrom(1,0,track,1,0,count);
            }
            run(master,sum);
            for(int n=0;n<count;++n)for(int c=0;c<2;++c){const float x=sum.getSample(c,n);stream.write(reinterpret_cast<const char*>(&x),sizeof(float));}
        }
    }
    std::cout<<"LISTENING: 4 synthetic 32-stem mixes rendered; not a preference result"<<std::endl;
}
}
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    try {
        require(argc==4,"usage: Evidence output-dir synthetic-stems-dir raw-renders-dir");
        const std::filesystem::path out(argv[1]);std::filesystem::create_directories(out);std::filesystem::create_directories(argv[3]);
        spectral(out);statesAndMeter(out);benchmark(out);listening(argv[2],argv[3]);
        return 0;
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<std::endl;return 1;}
}
