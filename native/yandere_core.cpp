#include "yandere_core.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <queue>
#include <set>

namespace yd {
namespace {
int dist(Vec a, Vec b) { return std::abs(a.x-b.x)+std::abs(a.y-b.y); }
std::string esc(const std::string& s) {
    std::string out;
    for(char c:s){
        if(c=='"'||c=='\\') out+='\\';
        if((unsigned char)c<0x20){ out+=' '; continue; }
        out+=c;
    }
    return out;
}
struct Color{uint8_t r,g,b;};
struct Canvas{
    int w=960,h=540; std::vector<Color> px;
    Canvas():px(w*h){}
    void set(int x,int y,Color c){ if(x>=0&&y>=0&&x<w&&y<h) px[y*w+x]=c; }
    void rect(int x,int y,int ww,int hh,Color c){ for(int j=y;j<y+hh;j++) for(int i=x;i<x+ww;i++) set(i,j,c); }
    void circle(int cx,int cy,int r,Color c){ for(int y=cy-r;y<=cy+r;y++) for(int x=cx-r;x<=cx+r;x++) if((x-cx)*(x-cx)+(y-cy)*(y-cy)<=r*r) set(x,y,c); }
    void ellipse(int cx,int cy,int rx,int ry,Color c){ for(int y=cy-ry;y<=cy+ry;y++) for(int x=cx-rx;x<=cx+rx;x++){ double dx=double(x-cx)/rx,dy=double(y-cy)/ry; if(dx*dx+dy*dy<=1) set(x,y,c);} }
    void tri(int x1,int y1,int x2,int y2,int x3,int y3,Color c){
        int minx=std::min({x1,x2,x3}),maxx=std::max({x1,x2,x3}),miny=std::min({y1,y2,y3}),maxy=std::max({y1,y2,y3});
        auto sign=[](int ax,int ay,int bx,int by,int cx,int cy){return (ax-cx)*(by-cy)-(bx-cx)*(ay-cy);};
        for(int y=miny;y<=maxy;y++) for(int x=minx;x<=maxx;x++){
            int d1=sign(x,y,x1,y1,x2,y2),d2=sign(x,y,x2,y2,x3,y3),d3=sign(x,y,x3,y3,x1,y1);
            bool neg=(d1<0)||(d2<0)||(d3<0),pos=(d1>0)||(d2>0)||(d3>0);
            if(!(neg&&pos)) set(x,y,c);
        }
    }
    void heart(int cx,int cy,int s,Color c){ circle(cx-s/2,cy-s/4,s/2,c); circle(cx+s/2,cy-s/4,s/2,c); tri(cx-s,cy,cx+s,cy,cx,cy+s+8,c); }
};
void drawGirl(Canvas& c,int x,int y,Color hair,Color dress,bool demon,bool senpai=false){
    if(demon){
        c.tri(x-72,y-18,x-10,y+24,x-78,y+62,{58,20,78});
        c.tri(x+72,y-18,x+10,y+24,x+78,y+62,{58,20,78});
        c.tri(x-30,y-50,x-6,y-50,x-38,y-96,{120,20,55});
        c.tri(x+30,y-50,x+6,y-50,x+38,y-96,{120,20,55});
        for(int i=0;i<8;i++) c.circle(x+34+i*7,y+82-i*5,5,{45,20,60});
        c.tri(x+82,y+28,x+104,y+48,x+78,y+58,{255,35,95});
    }
    c.tri(x-30,y+92,x+30,y+92,x,y+8,dress);
    c.rect(x-18,y+88,13,48,{255,220,205}); c.rect(x+6,y+88,13,48,{255,220,205});
    c.ellipse(x,y-18,34,42,{255,224,208});
    c.ellipse(x,y-42,39,34,hair);
    if(!senpai){ c.rect(x-39,y-42,18,78,hair); c.rect(x+21,y-42,18,78,hair); }
    c.ellipse(x,y-20,29,34,{255,224,208});
    Color eye=demon?Color{220,20,70}:Color{45,45,70};
    c.ellipse(x-12,y-18,5,9,eye); c.ellipse(x+12,y-18,5,9,eye);
    c.circle(x-10,y-22,2,{255,255,255}); c.circle(x+14,y-22,2,{255,255,255});
    c.ellipse(x-20,y-4,7,4,{255,150,175}); c.ellipse(x+20,y-4,7,4,{255,150,175});
    if(demon) c.heart(x,y+42,13,{255,35,95});
    if(senpai) c.rect(x-24,y+20,48,8,{255,215,80});
}
} // namespace

Game::Game() {
    map_ = {
        "############################",
        "#......DD......DD......S...#",
        "#..L...DD..H...DD..........#",
        "#......DD......DD....R.....#",
        "#..........................#",
        "#..####....####....####....#",
        "#..#..#....#..#....#..#..H.#",
        "#..####....####....####....#",
        "#.........H................#",
        "#....L..........DD....L....#",
        "#...............DD.........#",
        "#..H......####......####...#",
        "#.........####......####...#",
        "#..........................#",
        "#....S..........H......S...#",
        "############################",
    };
    heartItems_={{11,2},{25,6},{9,8},{3,11},{17,14}};
    rivals_={
        {"Mika",{20,3},{{20,3},{24,3},{24,8},{20,8}},0,false},
        {"Rina",{7,8},{{7,8},{12,8},{12,13},{7,13}},0,false},
        {"Sora",{15,13},{{15,13},{21,13},{21,9},{15,9}},0,false},
    };
    teacher_={"Teacher Kaede",{14,4},{{14,4},{24,4},{24,13},{4,13},{4,4}},0,false};
    rivals_[0].relationship=-10; rivals_[1].relationship=0; rivals_[2].relationship=5;
    items_={
        {"locker_key","Locker Key",'K',{5,2},false},
        {"sleep_potion","Sleep Potion",'P',{25,13},true},
        {"anonymous_letter","Anonymous Letter",'A',{2,8},true},
        {"gift","Gift for Ren",'G',{21,1},true},
        {"camera","Camera",'C',{13,13},false},
        {"demon_amulet","Demon Amulet",'M',{5,14},false},
    };
}
const std::vector<Mission>& Game::missions(){
    static const std::vector<Mission> defs={
        {"day1_hearts",1,"First Fragments","Collect 2 heart fragments",2,8,4},
        {"day1_observe",1,"Eyes on Ren","Watch Ren from 2-3 tiles away for 3 turns without the teacher seeing you",3,10,4},
        {"day2_rival",2,"Marked Territory","Scare off or eliminate 1 rival (E, X, or an item)",1,8,6},
        {"day2_locker",2,"Shadow in the Locker","Hide in a locker (L + E) for 3 turns",3,12,4},
        {"day2_hearts",2,"Almost There","Collect 4 heart fragments in total",4,8,4},
        {"day3_gift",3,"A Quiet Gift","Pick up the Gift (G) and give it to Ren with E",1,14,8},
        {"day3_final_heart",3,"The Last Fragment","Collect the 5th heart fragment",5,10,4},
        {"day3_confess",3,"Under the Sakura","Confess to Ren with E (relationship 50+)",1,0,0},
    };
    return defs;
}
const Mission& Game::currentMission() const { return missions()[missionIndex_]; }
const std::vector<DialogueScene>& Game::dialogues(){
    static const std::vector<DialogueScene> scenes={
        {"ren_chemistry","Ren","Yuna, are you okay? Can you tell me where the chemistry class is?",{
            {"Of course! Chemistry is past the fountain. Want me to walk you there?","sweet",8,0,0,-5,4,2,0,
             "Ren smiles. 'You are a lifesaver, Yuna.' Her heart does a little somersault."},
            {"Um... t-that way. Sorry, I get nervous around you...","shy",5,0,0,-2,0,5,0,
             "Ren chuckles softly. 'Cute. Thanks, Yuna.'"},
            {"Why? Who are you meeting in chemistry class?","jealous",2,0,0,7,-3,8,0,
             "Ren blinks. 'Just... class?' Yuna memorizes his schedule anyway."},
            {"Chemistry? I know every room you enter. Every. Single. One.","psychopath",-4,0,0,16,-6,12,4,
             "Ren laughs nervously and backs away. Inside, Yuna is delighted."},
        }},
        {"ren_gift","Ren","For me? Yuna, you really did not have to...",{
            {"I wanted to. You deserve nice things, Ren.","sweet",35,0,0,-6,8,3,0,
             "Ren beams and holds the gift like treasure. Relationship way up!"},
            {"I-it is nothing special. Please take it...","shy",30,0,0,-3,5,6,0,
             "Ren opens it gently. 'It is perfect. Thank you.'"},
            {"Take it. And remember who gave it to you. Only me.","jealous",22,0,0,8,0,10,0,
             "Ren nods quickly. The message landed - maybe too well."},
            {"Keep it close. I will know if you throw it away. I always know.","psychopath",12,0,0,16,-6,14,4,
             "Ren hugs the gift, smiling with a hint of fear. Yuna savors it."},
        }},
        {"rival_flirt","Rival","Ren, your smile should be illegal. Walk me to class?",{
            {"Excuse me, Ren and I were just talking. Join us?","sweet",4,0,5,-5,4,0,0,
             "Yuna defuses it with a smile. The rival backs off, confused."},
            {"He is busy. With me. Forever, actually.","jealous",2,0,-15,8,-3,8,2,
             "The rival retreats. Ren looks flattered and slightly alarmed."},
            {"Walk away. Now. Before the petals turn black.","psychopath",0,0,-30,16,-6,12,6,
             "Her eyes flash red. The rival flees the courtyard, trembling."},
            {"(Watch in silence. Memorize her face.)","obsessive",-6,0,-5,4,-6,14,0,
             "The flirting continues. Something inside Yuna starts to crack."},
        }},
        {"teacher_wallet","Yuna (inner voice)","Teacher Kaede's hand just brushed Ren's wallet. HIS WALLET. Why is she touching his things?!",{
            {"Breathe. She is a teacher. It means nothing. Breathe.","calm",0,5,0,-8,10,-4,0,
             "Yuna unclenches her fists. The paranoia ebbs, for now."},
            {"Excuse me, teacher, is everything alright here?","sweet",0,3,0,-3,4,0,0,
             "Kaede nods politely. Crisis averted, horns hidden."},
            {"Why were you touching Ren's wallet, teacher?","jealous",0,-15,0,12,-5,10,15,
             "Kaede's eyes narrow. 'Watch your tone, Yuna.' Suspicion rises."},
            {"(Stare. Do not blink. Let her feel it.)","psychopath",0,-25,0,18,-8,14,25,
             "The air goes cold. Kaede steps back - and starts watching Yuna."},
        }},
        {"scared_rival","Rival","P-please... I did not know Ren was yours. I swear!",{
            {"Go. And be happy - just far away from Ren.","sweet",0,0,10,-4,5,-2,0,
             "She nods and runs, grateful to be spared."},
            {"Sorry... I lost control for a second. Are you okay?","calm",0,0,20,-10,8,-4,0,
             "She stares, stunned by the apology, and hurries away."},
            {"Remember this feeling next time you look at him.","jealous",0,0,-20,14,-4,8,3,
             "She will remember. Oh, she will remember."},
            {"Run. I love it when they run.","psychopath",0,0,-30,18,-8,12,6,
             "Yuna giggles as the rival disappears. She is starting to enjoy this."},
        }},
        {"ren_library","Ren","Yuna, you found my hiding spot. The library is quieter than the courtyard, right?",{
            {"Quiet, warm, and full of stories. Mind if I read beside you?","sweet",9,0,0,-5,6,2,0,
             "Ren slides a book toward her. 'This one reminded me of you.'"},
            {"I-I only came because the sakura petals told me to...","shy",6,0,0,-2,2,6,0,
             "Ren laughs under his breath. 'Then thank the petals for me.'"},
            {"Who were you hiding from, Ren? Give me names.","jealous",2,0,0,7,-3,8,0,
             "Ren raises both hands. 'Homework. Just homework, I promise.'"},
            {"I memorized your seat, your shelf, your breathing pattern.","psychopath",-4,0,0,15,-6,12,3,
             "Ren closes his book very slowly. Yuna glows with pride."},
        }},
        {"ren_rooftop_lunch","Ren","The rooftop wind is perfect today. Want half of my melon bread, Yuna?",{
            {"Only if you take half of mine. That is the rule of cute lunches.","sweet",10,0,0,-6,8,2,0,
             "They trade halves like a tiny ceremony. Ren looks genuinely happy."},
            {"Sharing food with you... my heart is going to file a complaint.","shy",7,0,0,-3,3,7,0,
             "Ren grins. 'Tell your heart I said sorry. And thanks.'"},
            {"Did anyone else offer you lunch today? Anyone at all?","jealous",3,0,0,8,-3,9,0,
             "Ren shakes his head. 'You are the first. You usually are.'"},
            {"Eat. I counted every bite you took yesterday. Finish it.","psychopath",-3,0,0,15,-6,12,4,
             "Ren eats. Quickly. Yuna watches like a hawk in a pink dress."},
        }},
        {"ren_rain","Ren","Oh no, the rain caught us. Yuna, did you bring an umbrella?",{
            {"One umbrella, two people. Scoot closer, Ren.","sweet",11,0,0,-6,7,4,0,
             "Shoulder to shoulder under the umbrella, the rain sounds like applause."},
            {"I forgot mine on purpose... I mean, by accident! Accident!","shy",8,0,0,-2,2,8,0,
             "Ren pretends not to hear the first part, smiling at the puddles."},
            {"If some girl offers you hers, say no. Politely. Firmly.","jealous",3,0,0,8,-3,9,0,
             "Ren nods. 'One umbrella policy. Got it.'"},
            {"Rain cannot wash away my scent from you, Ren. Nothing can.","psychopath",-4,0,0,16,-7,13,4,
             "Ren steps under the umbrella anyway. Brave boy."},
        }},
        {"ren_festival","Ren","The academy festival is coming. Will you watch the fireworks with me, Yuna?",{
            {"Yes! I will bring sparklers, snacks, and my best smile.","sweet",12,0,0,-7,9,3,0,
             "Ren's ears turn pink. 'Then it is a date. A festival date.'"},
            {"Fireworks with you... I might faint before the first one.","shy",8,0,0,-3,4,8,0,
             "Ren offers his arm. 'Then lean on me. Problem solved.'"},
            {"Watch them with me. Only me. No wandering eyes.","jealous",4,0,0,8,-3,10,0,
             "Ren chuckles. 'You are hard to look away from anyway.'"},
            {"If a firework spells your name, Ren, that was me. All of them were me.","psychopath",-3,0,0,16,-6,14,5,
             "Ren looks at the sky with new respect and mild fear."},
        }},
        {"ren_notices","Ren","Yuna... people have been acting strange around you lately. Is everything okay?",{
            {"I am okay, Ren. I just get nervous because I care about you.","honest",9,0,0,-6,6,-2,0,
             "Ren softens. 'Then let me care back a little, okay?'"},
            {"Strange? M-me? I am the most normal girl here. Probably.","shy",5,0,0,-2,0,6,0,
             "Ren smiles, unconvinced but kind. 'Normal. Sure.'"},
            {"Who said that? Tell me who has been talking about me.","jealous",1,0,0,10,-5,11,3,
             "Ren winces. 'Nobody. Forget I asked.' Yuna does not forget."},
            {"They act strange because they know. Everyone knows you are mine.","psychopath",-6,0,0,18,-8,15,8,
             "Ren goes quiet. The sakura petals suddenly feel like ash."},
        }},
        {"rival_corridor","Rival","Watch where you are going, Yuna. Some of us have somewhere to be.",{
            {"Sorry! The hallway is narrow. After you.","sweet",0,0,8,-5,5,-2,0,
             "She blinks, disarmed, and sweeps past with less venom."},
            {"S-sorry... I was thinking about Ren again...","shy",0,0,3,-2,1,5,0,
             "She snorts. 'Of course you were.' But she moves aside."},
            {"Some of us are going to Ren. That would be me. Move.","jealous",0,0,-14,9,-3,8,2,
             "Her smile turns sharp. The corridor feels colder."},
            {"Bump into me again and the hallway will remember you fondly.","psychopath",0,0,-28,17,-6,12,6,
             "She backs against the wall, pale, and lets Yuna pass like royalty."},
        }},
        {"rival_help","Rival","Ugh, my notes scattered everywhere... Yuna, could you help me pick them up?",{
            {"Of course. Two pairs of hands, half the disaster.","sweet",0,0,18,-7,7,-3,0,
             "She stares. 'You are... actually nice?' The notes get gathered fast."},
            {"Okay, but if there is a love letter to Ren in here, I will cry.","shy",0,0,10,-3,3,5,0,
             "She laughs despite herself. 'No letters. Just math. Tragic math.'"},
            {"I will help. Then you owe me distance from Ren.","jealous",0,0,-6,8,-3,8,0,
             "She gathers her notes in silence. Debt recorded."},
            {"Pick them up yourself. I enjoy watching you kneel.","psychopath",0,0,-24,16,-6,11,5,
             "She scrambles for her notes and flees, clutching them like a shield."},
        }},
        {"rival_rumor","Rival","Have you heard the rumor? Someone saw horns near the fountain last night...",{
            {"Horns? Probably a costume. The drama club is dramatic.","sweet",0,0,6,-4,4,0,-6,
             "She shrugs. 'Maybe.' The rumor loses a little air."},
            {"That is scary... hold my hand? No? Okay.","shy",0,0,4,-2,1,4,-3,
             "She rolls her eyes, but the rumor sounds sillier out loud."},
            {"Careful spreading rumors. They have a way of finding their source.","jealous",0,0,-16,10,-4,9,4,
             "Her smile falters. 'It was just a joke, Yuna.'"},
            {"Horns, wings, and a tail. Tell everyone. I dare you.","psychopath",0,0,-30,18,-7,13,10,
             "She goes white. The rumor dies on her lips, buried by fear."},
        }},
        {"teacher_office","Teacher Kaede","Yuna. A word in my office, please. You have been... distracted lately.",{
            {"Yes, teacher. I will focus harder, I promise.","sweet",0,10,0,-5,5,-2,-8,
             "Kaede studies her, then nods. 'See that you do.'"},
            {"Distracted? I was just admiring the sakura. And Ren. Mostly Ren.","honest",0,4,0,-2,2,5,0,
             "Kaede sighs the sigh of teachers everywhere. 'At least you are honest.'"},
            {"Distracted by what, exactly? Who reported me?","jealous",0,-10,0,9,-4,8,8,
             "Kaede's pen stops moving. 'That reaction is noted, Yuna.'"},
            {"(Smile with too many teeth. Say nothing.)","psychopath",0,-20,0,16,-7,12,16,
             "Kaede closes her notebook slowly. 'We will talk again.'"},
        }},
        {"teacher_praise","Teacher Kaede","Your last essay was excellent, Yuna. Whatever you are doing, keep it up.",{
            {"Thank you, teacher! I wrote it under the sakura.","sweet",0,12,0,-6,8,-3,-6,
             "Kaede almost smiles. Almost. 'The sakura suits you.'"},
            {"R-really? I only rewrote it eleven times...","shy",0,8,0,-3,5,3,-3,
             "'Eleven drafts,' Kaede murmurs. 'That explains the polish.'"},
            {"Did Ren read it? Did he say anything about me?","jealous",0,-4,0,7,-2,9,2,
             "Kaede pinches the bridge of her nose. 'Focus, Yuna.'"},
            {"I can write about other things too, teacher. Darker things.","psychopath",0,-14,0,15,-6,12,10,
             "Kaede's praise dies in her throat. She watches Yuna leave."},
        }},
        {"teacher_warning","Teacher Kaede","Yuna, this is a warning. The other students are frightened of you.",{
            {"I understand, teacher. I will be gentler. I mean it.","calm",0,10,0,-9,7,-4,-12,
             "Kaede exhales. 'Good. Gentle suits you better than you think.'"},
            {"Frightened? But I practiced my cute smile all morning...","shy",0,5,0,-4,3,2,-6,
             "Something in Kaede softens. 'Keep practicing, then.'"},
            {"Frightened students stay away from Ren. That is convenient.","jealous",0,-14,0,12,-5,10,12,
             "Kaede's voice drops. 'That attitude ends now, Yuna.'"},
            {"Good. Fear is honest. Fear keeps what is mine safe.","psychopath",0,-24,0,18,-8,14,22,
             "The office goes silent. Kaede reaches for her phone, slowly."},
        }},
        {"yuna_mirror","Yuna (inner voice)","The locker door reflects a girl with horns. Cute horns. Terrifying smile. Which one is real?",{
            {"Both. Cute and terrifying can share a face.","calm",0,0,0,-6,9,-3,0,
             "Yuna fixes her ribbon. The reflection winks back, almost kindly."},
            {"If Ren saw this face... would he still smile?","shy",4,0,0,-3,4,6,0,
             "Her heart answers before her fear can: he smiled yesterday."},
            {"The terrifying one. Let the rivals see her first.","jealous",0,0,0,10,-4,9,0,
             "Her eyes flash red in the reflection. Perfect."},
            {"Real? I am the only real thing in this academy. Ren is mine.","psychopath",0,0,0,17,-7,14,0,
             "The reflection grins wider than Yuna does. She grins back."},
        }},
        {"yuna_dream","Yuna (inner voice)","In the dream, Ren holds her hand under black sakura. 'Stay,' he says. The petals turn to hearts.",{
            {"I will stay, Ren. In dreams and in daylight.","sweet",8,0,0,-7,10,-4,0,
             "Yuna wakes hugging her pillow, determined and strangely peaceful."},
            {"Stay? Even with the horns? Even with... everything?","shy",6,0,0,-3,6,5,0,
             "Dream-Ren squeezes her hand. She wakes up blushing."},
            {"Stay, and never look at anyone else. Promise me in the dream too.","jealous",2,0,0,9,-3,11,0,
             "Dream-Ren promises. Real Yuna writes it down, just in case."},
            {"Stay forever. I will lock the dream so you cannot leave.","psychopath",-2,0,0,17,-7,15,0,
             "She wakes smiling at the ceiling. Forever sounds short, honestly."},
        }},
        {"confession","Ren","Yuna... the sakura, the hearts, all of this. What are you trying to tell me?",{
            {"Ren, I love you. The real me - horns, wings, everything. Will you stay?","sweet",10,0,0,-8,10,-6,0,
             "Ren takes her hands. 'I stay. All of you.'"},
            {"I am a demon, Ren. I hid it because I was afraid of losing you.","honest",6,0,0,-2,6,0,0,
             "Ren breathes out slowly. 'Thank you for trusting me.'"},
            {"You are mine, Ren. You always were. Say yes.","obsessive",2,0,0,8,-3,10,0,
             "Ren swallows, then smiles. 'Yes. I am yours.'"},
            {"Say yes, Ren. You do not want to see what happens if you say no.","psychopath",-5,0,0,16,-8,16,8,
             "Ren says yes with shaking hands. Yuna has never been happier."},
        }},
    };
    return scenes;
}
std::string Game::brutalityBandFor(int value){
    if(value<20) return "Sweet";
    if(value<40) return "Jealous";
    if(value<60) return "Obsessive";
    if(value<80) return "Paranoid";
    return "Psychopath";
}
std::string Game::brutalityBand() const { return brutalityBandFor(brutality_); }
std::string Game::tone() const {
    if(brutality_>=80) return "psychopath";
    if(brutality_>=60) return "dark";
    if(brutality_>=40) return "uneasy";
    return "bright";
}
std::string Game::innerVoice() const {
    if(brutality_>=80) return "They all fear me now. Good. Fear keeps Ren mine.";
    if(brutality_>=60) return "Someone touched his wallet. Someone is always touching his things...";
    if(brutality_>=40) return "Mine. He is mine. Why do they keep looking at him?";
    if(brutality_>=20) return "Just be cute, Yuna. Cute girls get confessions.";
    return "Today will be a good day. Ren smiled at me once already.";
}
void Game::changeBrutality(int delta){
    brutality_=std::clamp(brutality_+delta,0,100);
}
int Game::renGain(int base) const {
    if(brutality_<20) return base+2;          // sweet social bonus
    if(brutality_>=80) return std::max(0,base/2); // psychopath penalty
    if(brutality_>=60) return std::max(0,base-1);
    return base;
}
void Game::startDialogue(const std::string& id,int rivalIndex){
    for(std::size_t i=0;i<dialogues().size();i++) if(id==dialogues()[i].id){
        activeDialogue_=int(i);
        dialogueRival_=rivalIndex;
        dialogueSpeaker_=dialogues()[i].speaker;
        dialogueLine_=dialogues()[i].line;
        seenDialogues_.insert(id);
        if(id=="ren_notices"&&brutality_>=60)
            dialogueLine_="Yuna... the other students cross the hall to avoid you. "
                          "And your eyes... they were red just now, were they not?";
        if(rivalIndex>=0&&rivalIndex<(int)rivals_.size()&&dialogueSpeaker_=="Rival")
            dialogueSpeaker_=rivals_[rivalIndex].name;
        message_=dialogueSpeaker_+": \""+dialogueLine_+"\" (choose 1-"+
                 std::to_string(dialogues()[i].choices.size())+")";
        return;
    }
}
void Game::chooseDialogue(int index){
    if(activeDialogue_<0) return;
    const DialogueScene& scene=dialogues()[activeDialogue_];
    if(index<0||index>=(int)scene.choices.size()){
        message_="Choose an answer: press 1-"+std::to_string(scene.choices.size())+".";
        return;
    }
    const DialogueChoice& c=scene.choices[index];
    std::string id=scene.id;
    activeDialogue_=-1;
    changeRelationship(renRelationship_,c.renDelta);
    changeRelationship(teacher_.relationship,c.teacherDelta);
    if(dialogueRival_>=0&&dialogueRival_<(int)rivals_.size())
        changeRelationship(rivals_[dialogueRival_].relationship,c.rivalDelta);
    changeBrutality(c.brutalityDelta);
    sanity_=std::clamp(sanity_+c.sanityDelta,0,100);
    obsession_=std::clamp(obsession_+c.obsessionDelta,0,100);
    suspicion_=std::clamp(suspicion_+c.suspicionDelta,0,100);
    message_=c.response;
    if((id=="rival_flirt"||id=="rival_corridor"||id=="rival_help"||id=="rival_rumor")
       &&std::string(c.tone)=="psychopath"&&dialogueRival_>=0){
        rivals_[dialogueRival_].scared=true;
        updateMissions();
    }
    if(id=="ren_gift"&&!giftGiven_){
        giftGiven_=true;
        for(auto& it:items_) if(std::string(it.id)=="gift") it.used=true;
        updateMissions();
    }
    if(id=="confession"){
        status_=Status::Won; missionsCompleted_=8;
        if(brutality_>=80) ending_="dark_confession";
        else if(renRelationship_>=90) ending_="special_confession";
        else if(brutality_<20) ending_="sweet_confession";
        else ending_="confession";
        message_+=ending_=="dark_confession"
            ?" DARK ENDING: Ren is hers - and the whole academy knows to be afraid."
            :ending_=="special_confession"
            ?" SPECIAL ENDING: 'I knew. I love you anyway.'"
            :ending_=="sweet_confession"
            ?" SWEET ENDING: love, won gently, under the sakura."
            :" GOOD ENDING: Ren accepts the real demon girl.";
    }
    dialogueRival_=-1;
}
void Game::checkEvents(bool importantMessage){
    if(status_!=Status::Playing||activeDialogue_>=0) return;
    // Yuna alone: mirror in the locker, then a dream once the story deepens.
    if(hidden_&&!seenDialogues_.count("yuna_mirror")){
        startDialogue("yuna_mirror"); return;
    }
    if(hidden_&&missionIndex_>=4&&!seenDialogues_.count("yuna_dream")){
        startDialogue("yuna_dream"); return;
    }
    // Paranoia: exaggerated triggers when brutality is high.
    if(brutality_>=60&&tick_-lastParanoiaTick_>=30&&dist(teacher_.pos,senpai_)<=4){
        lastParanoiaTick_=tick_;
        startDialogue("teacher_wallet");
        return;
    }
    if(brutality_>=60&&tick_%37==0&&!importantMessage){
        sanity_=std::max(0,sanity_-3);
        obsession_=std::min(100,obsession_+2);
        message_="Paranoia: did someone just touch Ren's wallet?! Yuna's claws ache.";
        return;
    }
    // Flirting events: other girls approach Ren when Yuna seems harmless.
    int flirtInterval=brutality_<20?35:brutality_<40?50:brutality_<60?80:100000;
    if(missionIndex_>=2&&tick_-lastFlirtTick_>=flirtInterval){
        for(std::size_t i=0;i<rivals_.size();i++){
            auto& r=rivals_[i];
            if(!r.scared&&!r.eliminated&&dist(r.pos,senpai_)<=5&&dist(player_,senpai_)<=9){
                lastFlirtTick_=tick_;
                startDialogue("rival_flirt",int(i));
                return;
            }
        }
    }
}
int Game::missionProgress() const {
    switch(missionIndex_){
        case 0: return std::min(hearts_,2);
        case 1: return std::min(observeTurns_,3);
        case 2: {
            int scared=0; for(auto& r:rivals_) if(r.scared||r.eliminated) scared++;
            return std::min(scared,1);
        }
        case 3: return std::min(hideTurns_,3);
        case 4: return std::min(hearts_,4);
        case 5: return giftGiven_?1:0;
        case 6: return std::min(hearts_,5);
        default: return status_==Status::Won?1:0;
    }
}
void Game::updateMissions(){
    if(status_!=Status::Playing) return;
    // Stay-in-place mission counters (only count during their mission).
    if(missionIndex_==1){
        int d=dist(player_,senpai_);
        if(d>=2&&d<=3&&!seenByTeacher_) observeTurns_++;
        else if(seenByTeacher_&&observeTurns_>0) observeTurns_--;
    }
    if(missionIndex_==3&&hidden_) hideTurns_++;
    while(missionIndex_<7&&missionProgress()>=currentMission().target){
        const Mission& done=currentMission();
        sanity_=std::min(100,sanity_+done.rewardSanity);
        obsession_=std::max(0,obsession_-done.rewardObsession);
        missionsCompleted_++;
        missionIndex_++;
        if(std::string(done.id)=="day1_observe") changeRelationship(renRelationship_,15);
        if(std::string(done.id)=="day2_locker") changeRelationship(teacher_.relationship,5);
        message_+=" Mission complete: "+std::string(done.title)+"! New mission (Day "+
                  std::to_string(currentMission().day)+"): "+currentMission().objective+".";
    }
}
char Game::tile(Vec p) const {
    if(p.y<0||p.y>=(int)map_.size()||p.x<0||p.x>=(int)map_[p.y].size()) return '#';
    return map_[p.y][p.x];
}
bool Game::walkable(Vec p) const { char t=tile(p); return t!='#'&&t!='D'; }
bool Game::occupied(Vec p, const Npc* except) const {
    if(p.x==player_.x&&p.y==player_.y) return true;
    if(p.x==senpai_.x&&p.y==senpai_.y) return true;
    if(except!=&teacher_&&p.x==teacher_.pos.x&&p.y==teacher_.pos.y) return true;
    for(auto& r:rivals_) if(!r.scared&&!r.eliminated&&except!=&r&&p.x==r.pos.x&&p.y==r.pos.y) return true;
    return false;
}
void Game::moveNpc(Npc& n,bool isRival){
    if(n.scared || n.eliminated || n.route.empty()) return;
    // Fear aura: at high brutality, rivals flee from Yuna instead of patrolling.
    if(isRival&&brutality_>=60&&!hidden_&&dist(n.pos,player_)<=4){
        if(tick_%2==0) return; // trembling with fear: she hesitates, so Yuna can catch her
        const Vec dirs[4]={{1,0},{-1,0},{0,1},{0,-1}};
        Vec best=n.pos; int bestDist=dist(n.pos,player_);
        for(Vec d:dirs){
            Vec nxt{n.pos.x+d.x,n.pos.y+d.y};
            if(walkable(nxt)&&!occupied(nxt,&n)&&dist(nxt,player_)>bestDist){
                best=nxt; bestDist=dist(nxt,player_);
            }
        }
        n.pos=best;
        return;
    }
    Vec target=n.route[n.waypoint];
    if(n.pos.x==target.x&&n.pos.y==target.y){
        n.waypoint=(n.waypoint+1)%n.route.size();
        target=n.route[n.waypoint];
    }
    // BFS: NPCs walk around walls/desks instead of getting stuck forever
    // (the teacher used to freeze at (24,10) against the row-11 wall).
    std::queue<Vec> q;
    std::set<std::pair<int,int>> seen;
    std::vector<std::pair<Vec,Vec>> parent; // (node, parent)
    q.push(n.pos); seen.insert({n.pos.x,n.pos.y});
    auto findParent=[&](Vec v)->Vec{
        for(auto& pr:parent) if(pr.first.x==v.x&&pr.first.y==v.y) return pr.second;
        return v;
    };
    bool found=false;
    while(!q.empty()&&!found){
        Vec cur=q.front(); q.pop();
        const Vec dirs[4]={{1,0},{-1,0},{0,1},{0,-1}};
        for(Vec d:dirs){
            Vec nxt{cur.x+d.x,cur.y+d.y};
            if(seen.count({nxt.x,nxt.y})||!walkable(nxt)) continue;
            if(occupied(nxt,&n)&&!(nxt.x==target.x&&nxt.y==target.y)) continue;
            seen.insert({nxt.x,nxt.y});
            parent.push_back({nxt,cur});
            if(nxt.x==target.x&&nxt.y==target.y){ found=true; break; }
            q.push(nxt);
        }
    }
    if(!found) return;
    Vec step=target;
    while(!(findParent(step).x==n.pos.x&&findParent(step).y==n.pos.y)){
        Vec par=findParent(step);
        if(par.x==step.x&&par.y==step.y) return;
        step=par;
    }
    if(!occupied(step,&n)) n.pos=step;
}
bool Game::hasItem(const std::string& id) const {
    for(auto& it:items_) if(id==it.id) return it.owned&&!it.used;
    return false;
}
int Game::rivalsEliminated() const {
    int n=0; for(auto& r:rivals_) if(r.eliminated) n++; return n;
}
void Game::changeRelationship(int& value,int delta){
    value=std::clamp(value+delta,-100,100);
}
bool Game::teacherWitnesses() const {
    if(dist(player_,teacher_.pos)>4) return false;
    Vec mid{(player_.x+teacher_.pos.x)/2,(player_.y+teacher_.pos.y)/2};
    return walkable(mid);
}
void Game::collectIfNeeded(){
    auto it=std::find_if(heartItems_.begin(),heartItems_.end(),[&](Vec p){return p.x==player_.x&&p.y==player_.y;});
    if(it!=heartItems_.end()){
        heartItems_.erase(it); hearts_++; obsession_=std::min(100,obsession_+11); sanity_=std::min(100,sanity_+8);
        message_="Heart fragment collected. Yuna's demon heart races.";
        return;
    }
    for(auto& item:items_){
        if(!item.owned&&item.pos.x==player_.x&&item.pos.y==player_.y){
            item.owned=true;
            int slot=int(&item-&items_[0])+1;
            message_=std::string("Picked up: ")+item.name+" (key "+std::to_string(slot)+
                     (item.consumable?", consumable).":", permanent).");
            return;
        }
    }
}
void Game::eliminateRival(Npc& rival,const std::string& method){
    // Fictional, non-graphic elimination: banishment, sleep, or social expulsion.
    bool witnessed=teacherWitnesses();
    rival.eliminated=true; rival.eliminationMethod=method;
    changeRelationship(rival.relationship,-100);
    for(auto& other:rivals_) if(&other!=&rival&&!other.eliminated&&!other.scared)
        changeRelationship(other.relationship,-20);
    // Psychopath bonus: elimination costs less sanity when she enjoys it.
    int darkDiscount=brutality_>=80?8:brutality_>=60?4:0;
    if(method=="banishment"){
        sanity_=std::max(0,sanity_-std::max(0,(hasItem("demon_amulet")?12:25)-darkDiscount));
        obsession_=std::min(100,obsession_+8);
        suspicion_=std::min(100,suspicion_+(witnessed?45:10));
        changeBrutality(22);
        message_=rival.name+" was banished to the demon realm in a swirl of black petals. Gone.";
    } else if(method=="sleep_potion"){
        sanity_=std::max(0,sanity_-std::max(0,5-darkDiscount));
        obsession_=std::min(100,obsession_+6);
        suspicion_=std::min(100,suspicion_+(witnessed?30:5));
        changeBrutality(14);
        message_=rival.name+" sipped the sleep potion and will nap through the rest of the day. Out of the way.";
    } else { // anonymous_letter
        obsession_=std::min(100,obsession_+3);
        suspicion_=std::min(100,suspicion_+(witnessed?10:2));
        changeBrutality(8);
        message_="The anonymous letter worked: "+rival.name+" was expelled after the scandal. No one suspects Yuna.";
    }
    if(brutality_>=80) message_+=" Yuna smiles. She is starting to enjoy this.";
    if(witnessed){
        changeRelationship(teacher_.relationship,-25);
        message_+=" Teacher Kaede saw something! Suspicion spikes.";
    }
    updateMissions();
}
void Game::banishRival(){
    for(auto& r:rivals_) if(!r.scared&&!r.eliminated&&dist(player_,r.pos)<=1){
        eliminateRival(r,"banishment");
        return;
    }
    message_="No rival close enough to banish. Stand next to one and press X.";
}
void Game::useItem(int slot){
    if(slot<0||slot>=(int)items_.size()) return;
    Item& item=items_[slot];
    if(!item.owned){ message_=std::string("You do not have the ")+item.name+" yet. Find it in the academy."; return; }
    if(item.used){ message_=std::string("The ")+item.name+" is already used up."; return; }
    std::string id=item.id;
    if(id=="locker_key"){
        // Hide/unhide from inside or right next to a locker.
        bool nearLocker=tile(player_)=='L';
        const Vec dirs[4]={{1,0},{-1,0},{0,1},{0,-1}};
        for(Vec d:dirs) if(tile({player_.x+d.x,player_.y+d.y})=='L') nearLocker=true;
        if(nearLocker){
            hidden_=!hidden_;
            message_=hidden_?"The Locker Key clicks shut. Yuna is perfectly hidden."
                            :"Yuna slips out of the locker.";
        } else message_="The Locker Key only works next to a locker (L). While hidden, it calms Yuna.";
        return;
    }
    if(id=="sleep_potion"||id=="anonymous_letter"){
        int range=(id=="anonymous_letter")?2:1;
        for(auto& r:rivals_) if(!r.scared&&!r.eliminated&&dist(player_,r.pos)<=range){
            item.used=true;
            eliminateRival(r,id);
            return;
        }
        message_=id=="anonymous_letter"
            ?"No rival within 2 tiles to frame with the Anonymous Letter."
            :"No rival next to Yuna for the Sleep Potion.";
        return;
    }
    if(id=="gift"){
        message_=dist(player_,senpai_)<=1
            ?"Press E next to Ren to hand over the gift."
            :"The Gift for Ren is in the backpack. Give it to him with E.";
        return;
    }
    if(id=="camera"){
        int d=dist(player_,senpai_);
        if(d>=2&&d<=4){
            obsession_=std::min(100,obsession_+5);
            changeRelationship(renRelationship_,renGain(2));
            changeBrutality(1);
            if(missionIndex_==1) observeTurns_++;
            message_="Click! A perfect photo of Ren for the secret album.";
        } else {
            bool shot=false;
            for(auto& r:rivals_) if(!r.scared&&!r.eliminated&&dist(player_,r.pos)<=3){
                changeRelationship(r.relationship,-10); changeBrutality(4); shot=true;
                message_="Click! Evidence photo of "+r.name+". She will hate this.";
                break;
            }
            if(!shot) message_="Nothing worth photographing here. Get 2-4 tiles from Ren.";
        }
        return;
    }
    if(id=="demon_amulet"){
        message_="The Demon Amulet hums: banishing costs less sanity, and the dash recharges faster.";
        return;
    }
}
void Game::interact(){
    if(dist(player_,senpai_)<=1){
        if(hearts_>=5&&missionIndex_>=7){
            if(renRelationship_>=50){
                startDialogue("confession");
            } else {
                message_="Ren is not close enough yet (relationship "+std::to_string(renRelationship_)+
                         "/50). Talk to him, give the gift, take photos first.";
            }
        } else if(!giftGiven_&&hasItem("gift")){
            startDialogue("ren_gift");
        } else if(!chemistrySeen_){
            chemistrySeen_=true;
            startDialogue("ren_chemistry");
        } else if([&]{
            // Ren scene queue, gated by story progress (mission index).
            const std::pair<const char*,int> queue[]={
                {"ren_library",0},{"ren_rooftop_lunch",1},{"ren_rain",2},
                {"ren_festival",4},{"ren_notices",5}};
            for(auto& [id,minMission]:queue){
                if(seenDialogues_.count(id)) continue;
                if(missionIndex_>=minMission||(std::string(id)=="ren_notices"&&brutality_>=60)){
                    startDialogue(id); return true;
                }
                return false; // next scene not unlocked yet: plain chat below
            }
            return false;
        }()){
            // dialogue opened by the queue above
        } else if(hearts_>=5){
            message_="Not yet. Finish the missions before the confession under the sakura.";
        } else {
            obsession_=std::min(100,obsession_+8);
            changeRelationship(renRelationship_,renGain(4));
            changeBrutality(-2); // kind conversation calms her
            message_="Ren smiles and chats for a moment. Relationship up a little.";
        }
        return;
    }
    if(dist(player_,teacher_.pos)<=1){
        // Teacher Kaede scenes: office first, then praise or warning by conduct.
        if(!seenDialogues_.count("teacher_office")){
            startDialogue("teacher_office"); return;
        }
        bool inTrouble=suspicion_>=35||brutality_>=60;
        if(inTrouble&&!seenDialogues_.count("teacher_warning")){
            startDialogue("teacher_warning"); return;
        }
        if(!inTrouble&&!seenDialogues_.count("teacher_praise")){
            startDialogue("teacher_praise"); return;
        }
        if(!seenDialogues_.count("teacher_warning")&&brutality_>=40){
            startDialogue("teacher_warning"); return;
        }
        message_="Teacher Kaede nods curtly. 'Back to class, Yuna.'";
        return;
    }
    for(std::size_t i=0;i<rivals_.size();i++){
        auto& r=rivals_[i];
        if(!r.scared&&!r.eliminated&&dist(player_,r.pos)<=1){
            // First talk with each rival is a scene; scaring comes after.
            const char* rivalScenes[]={"rival_corridor","rival_help","rival_rumor"};
            if(i<3&&!seenDialogues_.count(rivalScenes[i])){
                startDialogue(rivalScenes[i],int(i));
                return;
            }
            r.scared=true;
            int darkDiscount=brutality_>=80?6:brutality_>=60?3:0;
            sanity_=std::max(0,sanity_-(14-darkDiscount));
            obsession_=std::min(100,obsession_+7);
            changeBrutality(15);
            changeRelationship(r.relationship,-40);
            for(auto& other:rivals_) if(&other!=&r&&!other.eliminated&&!other.scared)
                changeRelationship(other.relationship,-10);
            bool witnessed=teacherWitnesses();
            if(witnessed){
                suspicion_=std::min(100,suspicion_+20);
                changeRelationship(teacher_.relationship,-10);
            }
            updateMissions();
            startDialogue("scared_rival",int(i));
            if(witnessed) message_+=" (Teacher Kaede noticed the scare!)";
            return;
        }
    }
    if(tile(player_)=='L'){ hidden_=!hidden_; message_=hidden_?"Yuna hid in the locker. The teacher cannot see her.":"Yuna left the locker."; return; }
    message_="Nothing to interact with here. The little demon tail swishes impatiently.";
}
void Game::dash(char dir){
    if(dashCooldown_>0){ message_="Wings tired. Wait for the demon dash cooldown."; return; }
    Vec d{0,0};
    if(dir=='w')d.y=-1; if(dir=='s')d.y=1; if(dir=='a')d.x=-1; if(dir=='d')d.x=1;
    Vec start=player_;
    for(int i=0;i<3;i++){ Vec n{player_.x+d.x,player_.y+d.y}; if(!walkable(n)||occupied(n))break; player_=n; }
    if(player_.x==start.x&&player_.y==start.y){
        message_="Dash blocked! No sanity cost, no cooldown.";
        return;
    }
    dashCooldown_=hasItem("demon_amulet")?3:5; sanity_=std::max(0,sanity_-5); hidden_=false;
    message_="Demon dash! Black petals burst down the hallway.";
}
void Game::updateDanger(bool importantMessage){
    bool seenByTeacher=false;
    if(!hidden_&&dist(player_,teacher_.pos)<=2){
        // No seeing through walls: the middle tile must be free.
        Vec mid{(player_.x+teacher_.pos.x)/2,(player_.y+teacher_.pos.y)/2};
        seenByTeacher=walkable(mid);
    }
    seenByTeacher_=seenByTeacher;
    if(seenByTeacher){
        suspicion_=std::min(100,suspicion_+24);
        changeRelationship(teacher_.relationship,-3);
        if(!importantMessage)
            message_="Teacher Kaede spotted suspicious horns. Run, or hide in a locker (L).";
    } else suspicion_=std::max(0,suspicion_-(hidden_&&hasItem("locker_key")?8:brutality_<20?6:brutality_>=80?2:4));
    if(hidden_&&hasItem("locker_key")) sanity_=std::min(100,sanity_+2);
    if(brutality_>=80&&tick_%5==0) sanity_=std::max(0,sanity_-2); // psychopath drain
    if(tick_%2==0) obsession_=std::max(0,obsession_-1); // obsession cools slowly between spikes
    if(!hidden_) for(auto& r:rivals_) if(!r.scared&&!r.eliminated&&dist(player_,r.pos)<=1){
        sanity_=std::max(0,sanity_-2); if(tick_%3==0) obsession_=std::min(100,obsession_+1);
    }
    if(sanity_<=0){
        sanity_=35; obsession_=std::min(100,obsession_+15);
        if(!importantMessage) message_="Sanity cracked for a moment. Yuna breathes and takes back control.";
    }
    if(suspicion_>=100) status_=Status::Caught;
    else if(obsession_>=100&&hearts_<5) status_=Status::ObsessionOverflow;
}
void Game::step(char input){
    if(status_!=Status::Playing) return;
    if(input>='A'&&input<='Z') input=char(input-'A'+'a');
    if(activeDialogue_>=0){
        // RPG dialogue: keys 1-4 choose an answer; the world waits.
        if(input>='1'&&input<='4'){
            tick_++;
            chooseDialogue(input-'1');
            if(status_==Status::Playing) updateMissions();
        } else {
            message_=dialogueSpeaker_+": \""+dialogueLine_+"\" (choose 1-"+
                     std::to_string(dialogues()[activeDialogue_].choices.size())+")";
        }
        return;
    }
    bool itemKey=input>='1'&&input<='6';
    if(input!='w'&&input!='a'&&input!='s'&&input!='d'&&input!='e'&&input!='q'&&input!='x'&&!itemKey){
        // Invalid input does not consume a turn or cooldown (fixed bug).
        message_="Use WASD, E interact/talk, Q demon dash, X banish, 1-6 use item (1-4 answer dialogues).";
        return;
    }
    tick_++;
    bool important=false;
    if(input=='e'){
        interact();
        important=true;
        if(status_==Status::Won) return; // a win cannot become a loss in the same turn
    } else if(input=='x'){
        banishRival();
        important=true;
    } else if(itemKey){
        useItem(input-'1');
        important=true;
    } else if(input=='q'){
        dash(lastDirection_); // dash in the last direction, not always right
        important=true;
    } else {
        lastDirection_=input;
        Vec n=player_;
        if(input=='w')n.y--; else if(input=='s')n.y++; else if(input=='a')n.x--; else n.x++;
        if(walkable(n)&&!occupied(n)){
            player_=n;
            if(tile(player_)!='L') hidden_=false;
        } else if(occupied(n)) message_="Someone is in the way! Use E to interact.";
        else message_="Academy wall. Not even demon girls walk through concrete... yet.";
    }
    int heartsBefore=hearts_;
    std::string msgBefore=message_;
    collectIfNeeded();
    if(hearts_>heartsBefore||message_!=msgBefore) important=true;
    if(tick_%2==0){ moveNpc(teacher_); for(auto&r:rivals_)moveNpc(r,true); }
    if(tick_%3==0){
        // Ren strolls out and back; no teleporting to the route start.
        Vec next=senpai_;
        if(senpaiDirection_>0){ if(senpai_.x<24)next.x++; else if(senpai_.y<8)next.y++; else senpaiDirection_=-1; }
        else { if(senpai_.y>3)next.y--; else if(senpai_.x>23)next.x--; else senpaiDirection_=1; }
        if(walkable(next)&&!occupied(next)) senpai_=next;
    }
    updateDanger(important);
    if(status_==Status::Playing) updateMissions();
    if(status_==Status::Playing) checkEvents(important);
    if(dashCooldown_>0)dashCooldown_--;
}
std::string Game::mapText() const {
    auto rows=map_;
    for(auto p:heartItems_) rows[p.y][p.x]='H';
    for(auto& item:items_) if(!item.owned) rows[item.pos.y][item.pos.x]=item.icon;
    rows[senpai_.y][senpai_.x]='R';
    for(auto&r:rivals_) if(!r.scared&&!r.eliminated) rows[r.pos.y][r.pos.x]='r';
    rows[teacher_.pos.y][teacher_.pos.x]='T';
    rows[player_.y][player_.x]=hidden_?'y':'Y';
    std::ostringstream out;
    for(auto&r:rows) out<<r<<"\n";
    return out.str();
}
std::string Game::stateJson() const {
    std::string st=status_==Status::Playing?"playing":status_==Status::Won?"won":status_==Status::Caught?"caught":"obsession_overflow";
    std::ostringstream o;
    o<<"{\"status\":\""<<st<<"\",\"tick\":"<<tick_
     <<",\"player\":{\"x\":"<<player_.x<<",\"y\":"<<player_.y<<"}"
     <<",\"hearts\":"<<hearts_<<",\"obsession\":"<<obsession_
     <<",\"suspicion\":"<<suspicion_<<",\"sanity\":"<<sanity_
     <<",\"hidden\":"<<(hidden_?"true":"false")
     <<",\"dash_cooldown\":"<<dashCooldown_
     <<",\"mission\":{\"index\":"<<missionIndex_
     <<",\"id\":\""<<currentMission().id<<"\""
     <<",\"day\":"<<currentMission().day
     <<",\"title\":\""<<esc(currentMission().title)<<"\""
     <<",\"objective\":\""<<esc(currentMission().objective)<<"\""
     <<",\"progress\":"<<missionProgress()
     <<",\"target\":"<<currentMission().target
     <<",\"completed\":"<<missionsCompleted_
     <<",\"total\":8}"
     <<",\"ending\":\""<<ending_<<"\""
     <<",\"brutality\":{\"value\":"<<brutality_
     <<",\"band\":\""<<brutalityBand()<<"\""
     <<",\"tone\":\""<<tone()<<"\""
     <<",\"darkness\":"<<(brutality_/100.0)
     <<",\"fear_aura\":"<<(brutality_>=60?"true":"false")
     <<",\"paranoia\":"<<(brutality_>=60?"true":"false")
     <<",\"flirt_risk\":\""<<(brutality_<20?"high":brutality_<40?"medium":brutality_<60?"low":"none")<<"\"}"
     <<",\"inner_voice\":\""<<esc(innerVoice())<<"\""
     <<",\"dialogue\":";
    if(activeDialogue_>=0){
        const DialogueScene& scene=dialogues()[activeDialogue_];
        o<<"{\"active\":true,\"id\":\""<<scene.id<<"\""
         <<",\"speaker\":\""<<esc(dialogueSpeaker_)<<"\""
         <<",\"line\":\""<<esc(dialogueLine_)<<"\",\"choices\":[";
        for(std::size_t i=0;i<scene.choices.size();i++){
            if(i)o<<",";
            o<<"{\"index\":"<<i+1<<",\"text\":\""<<esc(scene.choices[i].text)
             <<"\",\"tone\":\""<<scene.choices[i].tone<<"\"}";
        }
        o<<"]}";
    } else {
        o<<"{\"active\":false,\"id\":\"\",\"speaker\":\"\",\"line\":\"\",\"choices\":[]}";
    }
    o<<",\"inventory\":[";
    for(std::size_t i=0;i<items_.size();i++){
        auto& it=items_[i];
        if(i)o<<",";
        o<<"{\"slot\":"<<i+1<<",\"id\":\""<<it.id<<"\",\"name\":\""<<esc(it.name)
         <<"\",\"icon\":\""<<it.icon<<"\",\"consumable\":"<<(it.consumable?"true":"false")
         <<",\"owned\":"<<(it.owned?"true":"false")<<",\"used\":"<<(it.used?"true":"false")<<"}";
    }
    o<<"],\"relationships\":{\"ren\":"<<renRelationship_
     <<",\"teacher\":"<<teacher_.relationship<<",\"rivals\":[";
    for(std::size_t i=0;i<rivals_.size();i++){
        auto& r=rivals_[i];
        if(i)o<<",";
        o<<"{\"name\":\""<<esc(r.name)<<"\",\"value\":"<<r.relationship
         <<",\"scared\":"<<(r.scared?"true":"false")
         <<",\"eliminated\":"<<(r.eliminated?"true":"false")
         <<",\"method\":\""<<r.eliminationMethod<<"\"}";
    }
    o<<"]},\"message\":\""<<esc(message_)<<"\"}";
    return o.str();
}
bool Game::renderPpm(const std::string& path) const {
    Canvas c;
    for(int y=0;y<c.h;y++){
        double t=double(y)/c.h;
        Color sky{uint8_t(45+80*t),uint8_t(35+55*t),uint8_t(95+70*(1-t))};
        c.rect(0,y,c.w,1,sky);
    }
    c.circle(830,82,42,{255,225,170}); c.circle(815,72,38,{90,70,135});
    // Anime academy
    c.rect(130,150,700,285,{238,220,205});
    c.tri(100,155,480,55,860,155,{105,35,70});
    c.rect(430,300,100,135,{95,45,60});
    for(int row=0;row<3;row++) for(int col=0;col<7;col++){
        int x=165+col*92,y=185+row*72;
        c.rect(x,y,58,44,{70,95,145}); c.rect(x+5,y+5,48,34,{155,205,235});
        c.rect(x+27,y,4,44,{70,95,145});
    }
    c.rect(0,435,c.w,105,{65,125,78});
    c.rect(0,455,c.w,18,{215,190,160});
    // Sakuras
    for(int tx:{75,885}){
        c.rect(tx-10,300,20,150,{95,55,45});
        for(auto [dx,dy,r]:std::vector<std::array<int,3>>{{-45,-20,48},{35,-35,55},{0,-75,62},{-5,5,45}})
            c.circle(tx+dx,300+dy,r,{255,165,205});
    }
    for(int i=0;i<90;i++){
        int x=(i*83+tick_*7)%960,y=(i*47+tick_*3)%430;
        c.ellipse(x,y,5,3,{255,190,220});
    }
    // Characters placed from the map
    auto sx=[&](Vec p){return 90+p.x*28;};
    auto sy=[&](Vec p){return 330+std::min(2,p.y/6)*28;};
    drawGirl(c,sx(senpai_),sy(senpai_),{55,45,70},{45,65,120},false,true);
    for(auto&r:rivals_) if(!r.scared&&!r.eliminated) drawGirl(c,sx(r.pos),sy(r.pos),{150,90,45},{80,130,190},false);
    drawGirl(c,sx(teacher_.pos),sy(teacher_.pos),{35,30,35},{55,55,65},false);
    drawGirl(c,sx(player_),sy(player_),{25,15,35},{155,20,70},true);
    for(auto p:heartItems_) c.heart(sx(p),300+(p.y%4)*28,14,{255,45,105});
    // HUD
    c.rect(22,20,300,92,{20,12,35});
    auto bar=[&](int y,int v,Color col){c.rect(38,y,250,14,{70,60,85});c.rect(38,y,250*std::clamp(v,0,100)/100,14,col);};
    bar(36,obsession_,{255,35,95}); bar(58,suspicion_,{255,190,45}); bar(80,sanity_,{90,220,255});
    for(int i=0;i<hearts_;i++) c.heart(55+i*38,132,13,{255,45,105});
    std::ofstream f(path,std::ios::binary);
    if(!f)return false;
    f<<"P6\n"<<c.w<<" "<<c.h<<"\n255\n";
    for(auto p:c.px){char b[3]={(char)p.r,(char)p.g,(char)p.b};f.write(b,3);}
    return true;
}
} // namespace yd

extern "C" {
void* yd_create(){ return new yd::Game(); }
void yd_destroy(void* g){ delete static_cast<yd::Game*>(g); }
void yd_step(void* g,char input){ if(g) static_cast<yd::Game*>(g)->step(input); }
const char* yd_state_json(void* g){
    static thread_local std::string s; s=g?static_cast<yd::Game*>(g)->stateJson():"{}"; return s.c_str();
}
const char* yd_map_text(void* g){
    static thread_local std::string s; s=g?static_cast<yd::Game*>(g)->mapText():""; return s.c_str();
}
int yd_render_ppm(void* g,const char* path){ return (g&&path&&static_cast<yd::Game*>(g)->renderPpm(path))?1:0; }
}
