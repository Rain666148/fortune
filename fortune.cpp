#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <windows.h>
using namespace std;

// 求测人。卦象与四柱由古法定，不随人改；但解读（断语、宜忌、幸运、分数）随人而异
string gName;

// ==================== 基础工具 ====================
unsigned hashStr(const string& s) {
    unsigned h = 2166136261u;
    for (unsigned char c : s) { h ^= (unsigned)c; h *= 16777619u; }
    return h;
}
int pick(const string& key, const string& field, int n) {
    unsigned h = hashStr(key + "#" + field);
    h ^= h >> 16; h *= 2246822519u; h ^= h >> 13;
    return (int)(h % (unsigned)n);
}
void color(int c) { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c); }
void line() { color(8); puts("--------------------------------------------------"); color(7); }

string ask(const char* p) {
    printf("%s", p);
    string s;
    if (!getline(cin, s)) s.clear();
    return s;
}
int askInt(const char* p, int lo, int hi) {
    for (int t = 0; t < 200; t++) {
        string s = ask(p);
        if (s.empty()) return lo;
        bool ok = (int)s.size() <= 9;
        for (char c : s) if (c < '0' || c > '9') ok = false;
        if (ok) { int v = atoi(s.c_str()); if (v >= lo && v <= hi) return v; }
        color(12); puts("   没听清，再来一次。"); color(7);
    }
    return lo;
}

// ==================== 干支 / 五行 ====================
const char* GAN[10] = {"甲","乙","丙","丁","戊","己","庚","辛","壬","癸"};
const char* ZHI[12] = {"子","丑","寅","卯","辰","巳","午","未","申","酉","戌","亥"};
const char* SX[12]  = {"鼠","牛","虎","兔","龙","蛇","马","羊","猴","鸡","狗","猪"};
const int   GAN_WX[10] = {0,0,1,1,2,2,3,3,4,4};         // 0木 1火 2土 3金 4水
const int   ZHI_WX[12] = {4,2,0,0,2,1,1,2,3,3,2,4};
const char* WX[5] = {"木","火","土","金","水"};

// 儒略日（够用：1900-2100）
long long jdn(int y, int m, int d) {
    int a = (14 - m) / 12;
    long long yy = y + 4800 - a;
    int mm = m + 12 * a - 3;
    return d + (153LL * mm + 2) / 5 + 365 * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}
// 日柱：以 2000-01-01 戊午日为基准
void dayPillar(long long j, int& g, int& z) {
    g = (int)((j + 9) % 10);
    z = (int)((j + 1) % 12);
}

// ==================== 六十四卦 ====================
// 下标 = 3 位二进制（初爻为最低位）：0坤 1艮 2坎 3巽 4震 5离 6兑 7乾
const char* GUA64[8][8] = {
{ // 上卦 坤
 "坤为地","地山谦","地水师","地风升","地雷复","地火明夷","地泽临","地天泰" },
{ // 上卦 艮
 "山地剥","艮为山","山水蒙","山风蛊","山雷颐","山火贲","山泽损","山天大畜" },
{ // 上卦 坎
 "水地比","水山蹇","坎为水","水风井","水雷屯","水火既济","水泽节","水天需" },
{ // 上卦 巽
 "风地观","风山渐","风水涣","巽为风","风雷益","风火家人","风泽中孚","风天小畜" },
{ // 上卦 震
 "雷地豫","雷山小过","雷水解","雷风恒","震为雷","雷火丰","雷泽归妹","雷天大壮" },
{ // 上卦 离
 "火地晋","火山旅","火水未济","火风鼎","火雷噬嗑","离为火","火泽睽","火天大有" },
{ // 上卦 兑
 "泽地萃","泽山咸","泽水困","泽风大过","泽雷随","泽火革","兑为泽","泽天夬" },
{ // 上卦 乾
 "天地否","天山遯","天水讼","天风姤","天雷无妄","天火同人","天泽履","乾为天" }
};
const char* GUA8[8] = {"坤","艮","坎","巽","震","离","兑","乾"};

void drawYao(int bit, bool moving, const char* label) {
    color(moving ? 13 : 15);
    if (bit) printf("    ━━━━━━━");
    else     printf("    ━━━ ━━━");
    if (moving) printf("   ○ 动");
    else        printf("       ");
    color(8);
    printf("  %s\n", label);
    color(7);
}

// ==================== 断语语料 ====================
const char* oracles[5][6] = {
 { "你手上这件事，卡住的地方不在方法，在你还没决定要不要真的做。",
   "你比自己以为的更接近，只是没人告诉过你已经走了多远。",
   "下一次机会来的时候，你会先怀疑它到底算不算机会。",
   "你缺的不是努力，是一段不被打断的时间。",
   "有人在你看不见的地方替你说了话。",
   "你最近丢掉的那件事，三个月后会回来找你。" },
 { "你在等的那个人，也在等一个不用自己先开口的契机。",
   "你不是不会表达，是只在确定安全的时候才表达。",
   "有个人记得你说过的一句闲话，记了很久。",
   "你怕的不是被拒绝，是被看穿。",
   "你最近一次心动，比你以为的更近。",
   "有些人你其实已经放下了，只是还没告诉别人。" },
 { "你身体这账不是突然坏的，是三个月来一笔一笔欠下的。",
   "你熬的不是夜，是第二天上午的清醒。",
   "有个地方一直隐隐不对劲，你去查过吗。",
   "你现在需要的不是运动，是睡够。",
   "你的肩颈比你的情绪更早报警。",
   "你喝的水，比你该喝的少一半。" },
 { "你最近会想买一件其实不需要的东西，忍三天就过去了。",
   "你的钱不是花在大事上，是漏在小事上。",
   "有一笔钱你忘了它还在。",
   "你借钱给别人的时候，心里已经知道收不回来了。",
   "未来一个月有一次意外支出，不算大。",
   "你不是缺钱，是缺一张能看懂的账单。" },
 { "你最近在等一个答复，其实你已经知道答案了。",
   "有一件事你一直没开口，不是不想说，是怕说出来就成真了。",
   "你比你以为的更能忍，也比你以为的更容易累。",
   "你最近一次真正的放松，比你以为的更久以前。",
   "你不是不喜欢热闹，是热闹之后要缓很久。",
   "你真正的敌人不是懒，是总想等状态好一点。" }
};
const char* yi[] = {"早睡","独处","收拾桌子","走远一点","把话说完","不回复","重读一本旧书","吃顿热的"};
const char* ji[] = {"熬夜","翻旧账","冲动下单","连连道歉","深夜做决定","解释自己","硬撑","接新活"};
const char* colors[] = {"靛青","赭石","月白","松绿","枣红","藏蓝","杏黄","烟灰"};
const char* closing[] = {
    "你不是没时间，是没把时间给自己。",
    "你能熬过去，但你不需要每次都熬。",
    "慢一点不算输，停下来才算。",
    "别人没那么在意你，所以你也不用那么在意别人。",
    "你已经做得比自己承认的多了。"
};

// ==================== 统一的"批"结构 ====================
struct Reading {
    string head;
    vector<string> body;
    string scoreLabel;
    unsigned seed;
};

void printReading(const Reading& r, int q) {
    puts("");
    color(14); printf(" %s\n", r.head.c_str()); color(7);
    line();
    for (size_t i = 0; i < r.body.size(); i++) {
        color(11); printf("%s\n", r.body[i].c_str()); color(7);
        Sleep(160);
    }
    line();
    string k = gName + "|" + to_string(r.seed);
    int oi = pick(k, string("o") + (char)('0' + q), 6);
    int iy = pick(k, "yi", 8), ij = pick(k, "ji", 8);
    int c1 = pick(k, "c1", 8), c2 = pick(k, "c2", 8);
    int lucky = 1 + pick(k, "num", 9);
    int sc = 58 + (int)(hashStr(k + "#sc") % 41);
    int dc = (int)(hashStr(k + "#dc") % 10);

    color(11); printf("  %s   ", r.scoreLabel.c_str()); color(15);
    printf("%d.%d\n", sc, dc);
    Sleep(240);
    color(11); printf("  一句话     "); color(15);
    printf("%s\n", oracles[q][oi]);
    Sleep(400);
    color(11); printf("  宜         "); color(10); printf("%s\n", yi[iy]); Sleep(160);
    color(11); printf("  忌         "); color(12); printf("%s\n", ji[ij]); Sleep(160);
    color(11); printf("  幸运色     "); color(15);
    printf("%s / %s          幸运数字：%d\n", colors[c1], colors[c2], lucky);
    Sleep(300);
    line();
    color(13); printf("  %s\n", closing[pick(k, "cl", 5)]);
    color(7);
}

// ==================== 一、生辰八字 ====================
void methodBazi(int q) {
    puts("\n【四柱推命】需要公历出生年月日时。");
    int y = askInt("  出生年（如 2007）：", 1900, 2100);
    int m = askInt("  月（1-12）：", 1, 12);
    int d = askInt("  日（1-31）：", 1, 31);
    int h = askInt("  时（0-23，不知道填 12）：", 0, 23);

    long long j = jdn(y, m, d);
    int yg = (int)((y - 4) % 10), yz = (int)((y - 4) % 12);
    int mz = m % 12;                                  // 公历2月≈寅月
    int firstGan = ((yg % 5) * 2 + 2) % 10;           // 五虎遁：甲己之年丙作首
    int mg = (firstGan + (mz - 2 + 12) % 12) % 10;
    int dg, dz; dayPillar(j, dg, dz);
    int hz = ((h + 1) / 2) % 12;
    int hg = ((dg % 5) * 2 + hz) % 10;                // 五鼠遁：甲己还加甲

    string pillar =
        string(GAN[yg]) + ZHI[yz] + " " + GAN[mg] + ZHI[mz] + " " +
        GAN[dg] + ZHI[dz] + " " + GAN[hg] + ZHI[hz];

    int cnt[5] = {0, 0, 0, 0, 0};
    cnt[GAN_WX[yg]]++; cnt[GAN_WX[mg]]++; cnt[GAN_WX[dg]]++; cnt[GAN_WX[hg]]++;
    cnt[ZHI_WX[yz]]++; cnt[ZHI_WX[mz]]++; cnt[ZHI_WX[dz]]++; cnt[ZHI_WX[hz]]++;

    int me = GAN_WX[dg];                 // 日主五行
    int help = cnt[me] + cnt[(me + 4) % 5];   // 同我 + 生我
    bool strong = help * 2 >= 8;

    string like;
    if (strong) like = string(WX[(me + 2) % 5]) + WX[(me + 3) % 5] + WX[(me + 1) % 5];
    else        like = string(WX[me]) + WX[(me + 4) % 5];

    Reading r;
    r.head = "命局：" + pillar + "  ·  日主 " + GAN[dg] + WX[me];
    char buf[128];
    snprintf(buf, sizeof(buf), "  四柱       %s", pillar.c_str());
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  五行       木%d 火%d 土%d 金%d 水%d",
             cnt[0], cnt[1], cnt[2], cnt[3], cnt[4]);
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  日主       %s%s（%s）", GAN[dg], WX[me],
             strong ? "身强，宜泄宜克" : "身弱，宜扶宜生");
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  喜用       %s", like.c_str());
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  生肖       %s", SX[yz]);
    r.body.push_back(buf);
    r.scoreLabel = "命局强度";
    r.seed = hashStr("bazi|" + pillar);
    printReading(r, q);
}

// ==================== 二、六爻 ====================
void methodLiuyao(int q) {
    puts("\n【六爻】三枚铜钱，背面为阳记 3，正面为阴记 2。");
    puts("  静心，默念所问之事，然后连摇六次。");
    puts("");
    int v[6];
    static const char* YAO[6] = {"初爻","二爻","三爻","四爻","五爻","上爻"};
    for (int k = 0; k < 6; k++) {
        Sleep(420);
        int a = (rand() % 2) ? 3 : 2;
        int b = (rand() % 2) ? 3 : 2;
        int c = (rand() % 2) ? 3 : 2;
        v[k] = a + b + c;
        const char* nm = (v[k] == 9) ? "老阳（阳动）"
                       : (v[k] == 6) ? "老阴（阴动）"
                       : (v[k] == 7) ? "少阳" : "少阴";
        color(15); printf("  %s  %d + %d + %d = %d  %s\n", YAO[k], a, b, c, v[k], nm);
        color(7);
    }
    puts("");
    color(8); puts("  ── 卦象（上爻在上，初爻在下） ──"); color(7);
    for (int k = 5; k >= 0; k--)
        drawYao(v[k] % 2, v[k] == 6 || v[k] == 9, YAO[k]);

    int ben[6], bian[6];
    for (int i = 0; i < 6; i++) {
        ben[i] = v[i] % 2;
        bian[i] = (v[i] == 9) ? 0 : (v[i] == 6) ? 1 : ben[i];
    }
    int ub = ben[3] | (ben[4] << 1) | (ben[5] << 2);
    int lb = ben[0] | (ben[1] << 1) | (ben[2] << 2);
    int ub2 = bian[3] | (bian[4] << 1) | (bian[5] << 2);
    int lb2 = bian[0] | (bian[1] << 1) | (bian[2] << 2);

    string name1 = GUA64[ub][lb];
    string name2 = GUA64[ub2][lb2];
    static const char* YAO2[6] = {"初爻","二爻","三爻","四爻","五爻","上爻"};
    string dong;
    for (int i = 0; i < 6; i++) if (v[i] == 6 || v[i] == 9) {
        if (!dong.empty()) dong += "、";
        dong += YAO2[i];
    }

    Reading r;
    r.head = "本卦 " + name1 + (dong.empty() ? "  ·  无动爻" : "  →  变卦 " + name2);
    char buf[160];
    snprintf(buf, sizeof(buf), "  上卦       %s    下卦 %s", GUA8[ub], GUA8[lb]);
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  动爻       %s", dong.empty() ? "无（以本卦卦辞断）" : dong.c_str());
    r.body.push_back(buf);
    if (!dong.empty()) {
        snprintf(buf, sizeof(buf), "  变卦       %s", name2.c_str());
        r.body.push_back(buf);
    }
    r.scoreLabel = "卦气";
    r.seed = hashStr("liuyao|" + name1 + "|" + name2);
    printReading(r, q);
}

// ==================== 三、梅花易数 ====================
void methodMeihua(int q) {
    puts("\n【梅花易数】心中默念所问，随口报两个数。");
    int n1 = askInt("  第一个数（1-999）：", 1, 999);
    int n2 = askInt("  第二个数（1-999）：", 1, 999);

    int upX = ((n1 - 1) % 8) + 1;        // 先天八卦数：乾1兑2离3震4巽5坎6艮7坤8
    int loX = ((n2 - 1) % 8) + 1;
    int ub = 8 - upX, lb = 8 - loX;
    int dong = ((n1 + n2 - 1) % 6) + 1;

    int bits[6];
    for (int i = 0; i < 3; i++) bits[i]     = (lb >> i) & 1;
    for (int i = 0; i < 3; i++) bits[3 + i] = (ub >> i) & 1;
    bits[dong - 1] ^= 1;
    int ub2 = bits[3] | (bits[4] << 1) | (bits[5] << 2);
    int lb2 = bits[0] | (bits[1] << 1) | (bits[2] << 2);

    static const char* YAO[6] = {"初爻","二爻","三爻","四爻","五爻","上爻"};
    Reading r;
    r.head = "得卦 " + string(GUA64[ub][lb]) + "  →  " + GUA64[ub2][lb2];
    char buf[160];
    snprintf(buf, sizeof(buf), "  上卦       %s（数 %d）    下卦 %s（数 %d）", GUA8[ub], upX, GUA8[lb], loX);
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  动爻       %s（%d + %d = %d，以六除之得 %d）",
             YAO[dong - 1], n1, n2, n1 + n2, dong);
    r.body.push_back(buf);
    if (dong <= 3)
        snprintf(buf, sizeof(buf), "  体用      下卦 %s 动，以为用；上卦 %s 为体", GUA8[lb], GUA8[ub]);
    else
        snprintf(buf, sizeof(buf), "  体用      上卦 %s 动，以为用；下卦 %s 为体", GUA8[ub], GUA8[lb]);
    r.body.push_back(buf);
    r.scoreLabel = "卦气";
    r.seed = hashStr("meihua|" + to_string(n1) + "|" + to_string(n2));
    printReading(r, q);
}

// ==================== 四、抽签 ====================
const char* poems[] = {
    "云开月正明，前路自分晓。",
    "枯木逢春发，旧事莫再提。",
    "行到水穷处，坐看云起时。",
    "不求人自至，守拙胜争先。",
    "风来帆已满，何必问西东。",
    "一灯照暗室，久坐见微光。",
    "莫向他人问，心头自有秤。",
    "守得三冬雪，方闻一树香。",
    "急水难留月，停舟待月来。",
    "路窄让一步，天宽自有余。"
};
const char* deng[] = {"上上签", "上吉签", "中平签", "中下签", "下下签"};

void methodQian(int q) {
    puts("\n【灵签】默念所问，签筒摇三下，抽一支。");
    for (int i = 0; i < 3; i++) { printf("  摇"); fflush(stdout); Sleep(320); }
    printf("  ……\n");
    Sleep(300);
    int no = rand() % 100 + 1;
    int lv = rand() % 5;
    const char* p = poems[rand() % 10];

    Reading r;
    r.head = string("第") + to_string(no) + "签   " + deng[lv];
    char buf[160];
    snprintf(buf, sizeof(buf), "  签诗       %s", p);
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  签解       %s", lv == 0 ? "诸事皆宜，所求必应，但勿贪。"
                                     : lv == 1 ? "事有可为，缓行则成。"
                                     : lv == 2 ? "不好不坏，全看你自己怎么做。"
                                     : lv == 3 ? "所求有阻，宜守不宜进。"
                                               : "此时莫动，退一步自安。");
    r.body.push_back(buf);
    r.scoreLabel = "签运";
    r.seed = hashStr("qian|" + to_string(no) + "|" + to_string(lv) + p);
    printReading(r, q);
}

// ==================== 五、塔罗 ====================
const char* TAROT[22] = {
    "愚者","魔术师","女祭司","皇后","皇帝","教皇","恋人","战车","力量","隐士","命运之轮",
    "正义","倒吊人","死神","节制","恶魔","高塔","星星","月亮","太阳","审判","世界"
};
const char* TAROT_KEY[22] = {
    "启程","主动","直觉","丰饶","秩序","传统","抉择","推进","克制","独处","转机",
    "代价","等待","结束","平衡","执念","崩塌","希望","迷雾","清明","清算","完成"
};

void methodTarot(int q) {
    puts("\n【塔罗】三张牌：过去、现在、未来。");
    puts("  洗牌中……");
    for (int i = 0; i < 3; i++) { printf("."); fflush(stdout); Sleep(380); }
    printf("\n");
    int used[3]; int cntU = 0;
    while (cntU < 3) { int t = rand() % 22; bool dup = false;
        for (int i = 0; i < cntU; i++) if (used[i] == t) dup = true;
        if (!dup) used[cntU++] = t; }
    const char* pos[3] = {"过去", "现在", "未来"};

    Reading r;
    r.head = "三牌阵";
    char buf[160];
    for (int i = 0; i < 3; i++) {
        bool rev = rand() % 2;
        snprintf(buf, sizeof(buf), "  %s       %s（%s位）  —  %s", pos[i],
                 TAROT[used[i]], rev ? "逆" : "正", TAROT_KEY[used[i]]);
        r.body.push_back(buf);
    }
    r.scoreLabel = "牌势";
    r.seed = hashStr("tarot|" + to_string(used[0]) + "|" + to_string(used[1]) + "|" + to_string(used[2]));
    printReading(r, q);
}

// ==================== 六、今日黄历 ====================
void methodHuangli(int q) {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    int y = lt->tm_year + 1900, mo = lt->tm_mon + 1, dd = lt->tm_mday;
    long long j = jdn(y, mo, dd);
    int dg, dz; dayPillar(j, dg, dz);
    int yg = (int)((y - 4) % 10), yz = (int)((y - 4) % 12);
    int chong = (dz + 6) % 12;

    char date[64];
    snprintf(date, sizeof(date), "%d-%02d-%02d", y, mo, dd);
    string key = string(date) + "|" + GAN[dg] + ZHI[dz];

    Reading r;
    char buf[160];
    snprintf(buf, sizeof(buf), "  公历       %s", date);
    r.head = string("黄历  ") + GAN[yg] + ZHI[yz] + "年  " + GAN[dg] + ZHI[dz] + "日";
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  日柱       %s%s（%s）", GAN[dg], ZHI[dz], WX[GAN_WX[dg]]);
    r.body.push_back(buf);
    snprintf(buf, sizeof(buf), "  冲        冲%s（%s）", SX[chong], ZHI[chong]);
    r.body.push_back(buf);
    r.scoreLabel = "今日";
    r.seed = hashStr("huangli|" + key);
    printReading(r, q);
}

// ==================== 主程序 ====================
int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    srand((unsigned)time(nullptr) ^ (unsigned)GetTickCount64());

    color(15);
    puts("==================================================");
    puts("           赛 博 算 命  ·  六 法   v2.0");
    puts("        （本程序不预测未来，只预测你的表情）");
    puts("==================================================");
    color(7);

    string name = ask("\n报上名来：");
    if (name.empty()) name = "无名氏";
    gName = name;

    while (true) {
        puts("");
        color(11);
        puts("  请选起卦之法：");
        color(7);
        puts("    1  生辰八字   ——  命定。报出生时间，推四柱五行");
        puts("    2  六爻       ——  随时。摇三枚铜钱六次，得本卦变卦");
        puts("    3  梅花易数   ——  随口。报两个数，起上下卦");
        puts("    4  抽签       ——  抽一支，看签诗");
        puts("    5  塔罗       ——  三张牌：过去·现在·未来");
        puts("    6  今日黄历   ——  看今天的干支宜忌");
        puts("    0  走了");
        int m = askInt("\n  选：", 0, 6);
        if (m == 0) break;

        puts("");
        color(11);
        puts("  想问什么？");
        color(7);
        puts("    1 前程    2 情缘    3 身体    4 财运    5 就问自己");
        int q = askInt("  选：", 1, 5) - 1;

        color(8);
        printf("\n（%s 起卦", name.c_str());
        for (int i = 0; i < 3; i++) { printf("."); fflush(stdout); Sleep(300); }
        printf("）\n");
        color(7);
        Sleep(250);

        switch (m) {
            case 1: methodBazi(q);    break;
            case 2: methodLiuyao(q);  break;
            case 3: methodMeihua(q);  break;
            case 4: methodQian(q);    break;
            case 5: methodTarot(q);   break;
            case 6: methodHuangli(q); break;
        }
        puts("");
        string again = ask("  再算一卦？(y/n)：");
        if (again.empty() || (again[0] != 'y' && again[0] != 'Y')) break;
    }

    color(8);
    color(7);
    return 0;
}
