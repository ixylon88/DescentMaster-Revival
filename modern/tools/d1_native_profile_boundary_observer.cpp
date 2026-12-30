// Data-free native owner witness: slot presentation and independent user-file transactions.
#include "scene/main_menu.h"
#include "scene/high_scores.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
using namespace descent;
using namespace descent::formats;
using namespace descent::scene;
using Key=MenuKey;
namespace fs=std::filesystem;
void check(bool condition,const char* why){if(!condition)throw std::runtime_error(why);}
struct Temp {
    fs::path path=fs::temp_directory_path()/("d1-profile-observer-"+std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    Temp(){check(fs::create_directory(path),"temporary directory");}
    ~Temp(){std::error_code e;fs::remove_all(path,e);}
};
Bytes read(const fs::path& path){return ReadUserFile(path,65536);}
D1Menu art(){
    D1Menu m;m.background.assign(320*200,0);
    for(unsigned i=0;i<256;++i){
        m.palette.colors[i]={std::uint8_t(i%64),std::uint8_t(i%64),std::uint8_t(i%64)};
        for(auto& row:m.palette.fade)row[i]=static_cast<std::uint8_t>(i);
    }
    m.normal.width=3;m.normal.height=4;m.normal.first=32;
    m.normal.glyphs.assign(103,MenuGlyph{3,Bytes(12,32),{}});
    m.text=m.normal;
    m.death=DeathDialog{m.background,m.background,m.normal,m.normal};
    m.scores.emplace();m.scores->small=m.normal;
    m.scores->difficulties={"0","1","2","3","4"};
    return m;
}
ResultLevel level(int number,bool stock=true){
    ResultLevel l;l.mine.number=number;l.registered_campaign=stock;l.robots=2;l.mine.hostages=1;return l;
}
void close_slots(MainMenu& page){
    if(page.Message())page.Advance(0,{Key::Enter});
    for(int i=0;i<3 && page.ShowingSlots();++i)page.Advance(0,{Key::Escape});
    check(!page.ShowingSlots()&&!page.FlightMenuOpen(),"slot dismissal");
}
void edit_both(MainMenu& page){
    page.OpenFlightOptions(page.Settings().auto_level!=0);
    check(page.FlightOptionsOpen(),"flight options open");
    // Shared effects slider, then private auto-level choice in the SAME poll.
    page.Advance(0,{Key::Home,Key::Left,Key::End,Key::Enter});
}
void close_options(MainMenu& page){
    if(page.Message())page.Advance(0,{Key::Enter});
    if(page.FlightOptionsOpen())page.Advance(0,{Key::Escape});
    check(!page.FlightOptionsOpen(),"options dismissal");
}

void run(const fs::path& root){
    const auto p=root/"PILOTS.DAT",o=root/"OPTIONS.DAT",h=root/"SCORES.HI";
    PilotFile pf(p);PreferenceFile of(o);HighScoreFile hf(h);
    auto opts=of.Load();auto roster=pf.Load(opts.PilotValues());auto table=hf.Load("Test");
    check(!fs::exists(p)&&!fs::exists(o)&&!fs::exists(h),"read created file");
    roster.Add("ALPHA",{3,1});roster.Add("BETA",{1,0});roster.last="ALPHA";
    check(roster.ReachLevel(5),"initial progress");pf.Save(roster);
    opts.effects=7;of.Save(opts);
    ScoreProgress campaign;gameplay::PlayerResources pilot{};pilot.score=65000;
    campaign.Finish(level(4),91,1);
    check(table.Insert(campaign.Result(pilot,3,"ALPHA"),"Synthetic"),"score not placed");hf.Save(table);
    const auto p0=read(p),o0=read(o),h0=read(h);
    check(p0.at(3)==4 && h0.size()==294,"initial format");
    auto menu=art();PilotArt pa;pa.palette=menu.palette;pa.panel=menu.background;
    pa.normal=pa.small=pa.heading=pa.selected=menu.normal;
    MainMenuLabels labels;labels.root.fill("A");labels.options.fill("A");labels.presets.fill("A");labels.sliders.fill("A");
    MainMenu page(menu,pa,labels,roster,opts);
    check(page.Pilots().HighestLevel()==5 && page.Settings().difficulty==3,"profile selection");
    SlotRows rows;rows[3]=SlotRow{"Synthetic",Bytes(100*50,1)};
    page.OpenFlightSlots(SlotMenu::Load,rows);
    check(page.ShowingSlots()&&page.Selection()==3,"load preview selection");
    page.Advance(0,{Key::Enter});
    check(page.Message()&&!page.Done(),"preview load reports unavailable");
    check(!page.SavePending(pf,of),"load preview queued a file action");
    close_slots(page);
    page.OpenFlightSlots(SlotMenu::Save,rows);
    check(page.ShowingSlots(),"save preview open");
    page.Advance(0,{Key::Enter});
    page.Advance(0,{'X',Key::Enter});
    check(page.Message()&&!page.Done(),"preview save reports unavailable");
    check(!page.SavePending(pf,of),"save preview queued a file action");
    close_slots(page);
    check(read(p)==p0&&read(o)==o0&&read(h)==h0,"slot preview changed user files");
    std::cout<<"slot preview: occupied row 3, save/load unavailable, 3 unchanged files\n";
    check(!page.EnterLevel(level(-1))&&!page.EnterLevel(level(4))&&!page.EnterLevel(level(27,false)),
          "secret, older or nonregistered entry advanced profile");
    check(page.EnterLevel(level(7))&&page.Pilots().HighestLevel()==7&&read(p)==p0,"entry before commit");
    check(page.SavePending(pf,of)&&!page.SavePending(pf,of),"entry pulse once");
    auto r7=PilotFile(p).Load();
    check(r7.HighestLevel()==7&&read(o)==o0&&read(h)==h0,"entry modified other store");
    r7.last="BETA";check(r7.HighestLevel()==1&&r7.Active().difficulty==1,"unrelated pilot modified");
    std::cout<<"entry: ALPHA 5 -> 7, BETA 1, secret/older/nonregistered refused\n";
    // First partial commit: pilot blocked, shared options succeed.
    const auto before=read(p);
    check(fs::create_directory(p.string()+".writing"),"pilot staging blocker");
    edit_both(page);
    check(page.EnterLevel(level(8)),"advance session progress");
    check(page.SavePending(pf,of)&&page.Message(),"partial commit not signalled");
    check(page.Pilots().HighestLevel()==8&&PilotFile(p).Load().HighestLevel()==7&&read(p)==before,
          "failed personal replacement changed on-disk roster");
    check(PreferenceFile(o).Load().effects==6&&read(h)==h0,"shared save not independent");
    check(!page.SavePending(pf,of)&&!page.EnterLevel(level(8)),"consumed failure unexpectedly retries");
    close_options(page);fs::remove(p.string()+".writing");
    pf.Save(page.Pilots()); // explicit recovery control, not an automatic retry in MainMenu
    check(PilotFile(p).Load().HighestLevel()==8&&PilotFile(p).Load().Active().auto_level==0,"explicit personal retry");
    std::cout<<"partial commit A: personal blocked (disk 7/session 8), shared effects 6, explicit retry 8\n";
    // Inverse partial commit: options blocked, profile succeeds.
    const auto oldopts=read(o);
    check(fs::create_directory(o.string()+".writing"),"options staging blocker");
    edit_both(page);check(page.EnterLevel(level(9)),"second progress");
    check(page.SavePending(pf,of)&&page.Message(),"inverse partial commit not signalled");
    check(PilotFile(p).Load().HighestLevel()==9 && PilotFile(p).Load().Active().auto_level==1 &&
          read(o)==oldopts && read(h)==h0,"inverse independent transaction");
    check(!page.SavePending(pf,of),"inverse failure pulse not consumed");
    fs::remove(o.string()+".writing");of.Save(page.Settings());
    check(PreferenceFile(o).Load().effects==5,"explicit shared retry");
    close_options(page);
    std::cout<<"partial commit B: shared blocked (disk 6/session 5), personal 9, explicit retry 5\n";
    // An outdated file owner must not reverse external progress.
    PilotFile stale(p);auto outdated=stale.Load();
    check(page.EnterLevel(level(10))&&page.SavePending(pf,of),"external progress update");
    const auto newest=read(p);outdated.last="BETA";bool refused=false;
    try{stale.Save(outdated);}catch(const FormatError&){refused=true;}
    check(refused&&read(p)==newest,"stale profile overwrote progress");
    check(!page.EnterLevel(level(7))&&!page.SavePending(pf,of),"older entry rewinds progress");
    check(read(h)==h0&&campaign.ticks==91&&campaign.first==4&&campaign.last==4,"profile touch changed ledger or scores");
    std::cout<<"stale roster refused, entry 7 cannot rewind 10; ledger 91 ticks and highscore unchanged\n";
    // A player's current score does not determine the original mine entry
    // score. Exercise the real calculation, not a reconstruction of it.
    gameplay::PlayerResources continued{};
    continued.score=13623;
    const auto correct=gameplay::CalculateBonus(continued,level(7).mine,12500,3);
    const auto wrong=gameplay::CalculateBonus(continued,level(7).mine,0,3);
    check(correct.skill==1100&&wrong.skill==13600&&wrong.total-correct.total==12500,
          "entry score control");
    ScoreProgress with_history=campaign, without_history;
    with_history.Finish(level(7),90,0);
    without_history.Finish(level(7),90,0);
    const auto good_score=with_history.Result(continued,3,"ALPHA");
    const auto missing_history=without_history.Result(continued,3,"ALPHA");
    check(with_history.ticks==181&&without_history.ticks==90&&good_score.seconds==3&&missing_history.seconds==1&&
          good_score.first==4&&missing_history.first==7&&good_score.last==missing_history.last,
          "campaign ledger control");
    std::cout<<"bonus: same current 13623, entry 12500/0 gives skill 1100/13600; ledger 181/90 ticks gives 3/1 seconds\n";
    // An invalid existing roster must not authorize a new write. Test a
    // separate synthetic path, never a user's real roster.
    const auto bad=root/"INVALID.DAT";
    const std::vector<Bytes> malformed={{},{'D','W','P',1,1,1},{'D','W','P',4,0,0},
        {'D','W','P',2,1,1,1,'X',5,0},{'D','W','P',2,0,0,0}};
    for(const auto& b:malformed){
        std::ofstream out(bad,std::ios::binary|std::ios::trunc);
        if(!b.empty())out.write(reinterpret_cast<const char*>(b.data()),b.size());
        out.close();PilotFile f(bad);bool invalid=false,blocked=false;
        try{(void)f.Load();}catch(const FormatError&){invalid=true;}
        try{f.Save(roster);}catch(const FormatError&){blocked=true;}
        std::ifstream in(bad,std::ios::binary);Bytes actual((std::istreambuf_iterator<char>(in)),{});
        check(invalid&&blocked&&actual==b,"invalid original not preserved");
    }
    std::cout<<"5 malformed pilot files preserved byte for byte\nPROFILE BOUNDARY PASS\n";
}
}
int main(){try{Temp t;run(t.path);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
