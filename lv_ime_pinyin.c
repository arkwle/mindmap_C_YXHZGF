/**
 * @file lv_ime_pinyin.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_ime_pinyin.h"
#if 1

#include <stdio.h>

/*********************
 *      DEFINES
 *********************/
#define MY_CLASS    &lv_ime_pinyin_class

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void lv_ime_pinyin_constructor(const lv_obj_class_t * class_p, lv_obj_t * obj);
static void lv_ime_pinyin_destructor(const lv_obj_class_t * class_p, lv_obj_t * obj);
static void lv_ime_pinyin_style_change_event(lv_event_t * e);
static void lv_ime_pinyin_kb_event(lv_event_t * e);
static void lv_ime_pinyin_cand_panel_event(lv_event_t * e);

static void init_pinyin_dict(lv_obj_t * obj, lv_pinyin_dict_t * dict);
static void pinyin_input_proc(lv_obj_t * obj);
static void pinyin_page_proc(lv_obj_t * obj, uint16_t btn);
static char * pinyin_search_matching(lv_obj_t * obj, char * py_str, uint16_t * cand_num);
static void pinyin_ime_clear_data(lv_obj_t * obj);

#if LV_IME_PINYIN_USE_K9_MODE
    static void pinyin_k9_init_data(lv_obj_t * obj);
    static void pinyin_k9_get_legal_py(lv_obj_t * obj, char * k9_input, const char * py9_map[]);
    static bool pinyin_k9_is_valid_py(lv_obj_t * obj, char * py_str);
    static void pinyin_k9_fill_cand(lv_obj_t * obj);
    static void pinyin_k9_cand_page_proc(lv_obj_t * obj, uint16_t dir);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/
const lv_obj_class_t lv_ime_pinyin_class = {
    .constructor_cb = lv_ime_pinyin_constructor,
    .destructor_cb  = lv_ime_pinyin_destructor,
    .width_def      = LV_SIZE_CONTENT,
    .height_def     = LV_SIZE_CONTENT,
    .group_def      = LV_OBJ_CLASS_GROUP_DEF_TRUE,
    .instance_size  = sizeof(lv_ime_pinyin_t),
    .base_class     = &lv_obj_class
};

#if LV_IME_PINYIN_USE_K9_MODE
static char * lv_btnm_def_pinyin_k9_map[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 20] = {\
                                                                                ",\0", "1#\0",  "abc \0", "def\0",  LV_SYMBOL_BACKSPACE"\0", "\n\0",
                                                                                ".\0", "ghi\0", "jkl\0", "mno\0",  LV_SYMBOL_KEYBOARD"\0", "\n\0",
                                                                                "?\0", "pqrs\0", "tuv\0", "wxyz\0",  LV_SYMBOL_NEW_LINE"\0", "\n\0",
                                                                                LV_SYMBOL_LEFT"\0", "\0"
                                                                               };

static lv_btnmatrix_ctrl_t default_kb_ctrl_k9_map[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 16] = { 1 };
static char   lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 2][LV_IME_PINYIN_K9_MAX_INPUT] = {0};
#endif

static char   lv_pinyin_cand_str[LV_IME_PINYIN_CAND_TEXT_NUM][4];
static char * lv_btnm_def_pinyin_sel_map[LV_IME_PINYIN_CAND_TEXT_NUM + 3];

#if LV_IME_PINYIN_USE_DEFAULT_DICT
lv_pinyin_dict_t lv_ime_pinyin_def_dict[] = {
    { "a", "阿啊锕嗄" },
    { "ai", "艾哎哀埃挨唉爱隘碍矮蔼癌砹皑欸嗳嗌嫒叆暧霭" },
    { "an", "安岸按氨俺案庵暗鞍黯桉胺埯唵铵谙鹌" },
    { "ang", "昂肮盎" },
    { "ao", "凹拗袄傲奥熬澳懊坳敖媪遨骜嗷璈獒聱螯翱鏊鳌鏖" },
    { "ba", "八巴扒叭坝把芭吧拔爸疤耙捌罢跋靶霸钯笆粑鲅魃灞" },
    { "bai", "白百败柏拜掰摆佰捭稗擘" },
    { "ban", "办半扳扮伴拌板版绊班般颁斑搬瓣阪坂柈钣瘢癍" },
    { "bang", "邦帮绑梆蚌棒傍谤榜膀磅镑𠳐浜蒡" },
    { "bao", "包报抱苞饱宝保胞豹堡雹鲍暴褒薄爆孢鸨趵葆龅煲褓" },
    { "bei", "贝北狈杯卑备背倍悖被辈悲惫碑孛邶呗陂钡焙蓓碚褙鞴鐾" },
    { "ben", "本奔笨坌苯贲栟畚锛" },
    { "beng", "泵崩绷蹦甭迸琫嘣甏镚" },
    { "bi", "匕比币必毕闭庇彼毙秘笔逼鄙痹碧蔽鼻弊壁避臂璧吡妣畀荜毖哔秕陛荸铋俾敝婢筚愎弼蓖跸滗裨箅薜篦嬖髀濞襞" },
    { "bian", "边贬变便扁匾遍编蝙辨辩辫鞭卞弁抃苄汴忭砭笾煸褊鳊" },
    { "biao", "表标彪杓飑俵婊裱摽骠膘飙镖鳔镳" },
    { "bie", "别瘪憋鳖蹩" },
    { "bin", "宾彬斌滨缤濒鬓玢傧摈槟殡膑镔豳髌" },
    { "bing", "丙冰并兵秉柄饼病禀邴炳摒" },
    { "bo", "卜伯驳拨泊波玻勃般剥菠舶脖博跛渤搏膊播簸帛钵钹铂饽亳啵鹁僰箔檗礴" },
    { "bu", "不布步补怖捕哺部埠簿卟钚逋晡瓿" },
    { "ca", "擦嚓" },
    { "cai", "才材财采菜彩猜裁睬蔡踩" },
    { "can", "灿参残蚕掺惭惨餐骖孱粲璨黪" },
    { "cang", "仓苍沧舱藏伧" },
    { "cao", "草曹槽操糙嘈漕螬" },
    { "ce", "册厕侧测策恻" },
    { "cen", "岑涔" },
    { "ceng", "层曾蹭噌" },
    { "cha", "叉岔刹茬茶查差插察汊杈衩诧姹搽嵖猹馇槎碴锸𥻗镲" },
    { "chai", "拆差柴豺钗侪虿" },
    { "chan", "产铲阐搀馋禅缠蝉颤忏觇谄谗婵廛潺骣澶镡蟾巉羼镵" },
    { "chang", "厂长场肠昌畅尝倡常唱偿猖敞伥苌怅昶菖徜阊惝娼嫦氅鲳" },
    { "chao", "抄吵炒钞巢超朝嘲潮耖晁焯" },
    { "che", "车扯彻撤澈坼砗掣" },
    { "chen", "臣尘辰沉忱陈衬称晨趁抻郴龀宸谌琛碜嗔瞋谶" },
    { "cheng", "成呈诚承城逞乘秤称盛程惩撑澄橙丞枨柽琤埕晟骋蛏裎塍瞠" },
    { "chi", "尺斥吃池弛驰赤迟齿侈持耻翅痴叱饬坻茌炽哧鸱蚩敕眵笞啻嗤媸墀踟瘛褫螭篪魑" },
    { "chong", "虫冲充宠重崇忡舂铳憧艟" },
    { "chou", "仇丑抽臭绸畴酬稠愁筹瞅杻俦惆踌瘳雠" },
    { "chu", "处出初除础畜厨锄储楚触雏橱矗刍杵怵绌俶楮滁搐蜍褚樗黜躇蹰" },
    { "chuai", "揣啜搋嘬踹" },
    { "chuan", "川传串穿船喘舛氚钏遄椽" },
    { "chuang", "创闯床疮窗幢怆" },
    { "chui", "吹垂炊捶椎锤陲棰槌" },
    { "chun", "纯春唇淳椿醇蠢莼鹑蝽" },
    { "chuo", "绰戳辍龊踔" },
    { "ci", "此次伺词刺差祠瓷赐辞慈磁雌茨呲疵跐鹚糍" },
    { "cong", "从丛匆囱葱聪苁枞淙琮骢璁熜" },
    { "cou", "凑辏腠" },
    { "cu", "促粗醋簇徂殂猝酢蔟蹙蹴" },
    { "cuan", "窜篡汆撺镩蹿爨" },
    { "cui", "脆崔悴催摧粹翠萃啐淬毳瘁榱璀" },
    { "cun", "寸存村忖皴" },
    { "cuo", "挫措搓错撮厝嵯锉矬痤磋蹉" },
    { "da", "大打达搭答瘩沓怛妲耷笪嗒跶靼褡鞑" },
    { "dai", "歹代呆带贷待怠袋逮戴呔岱迨骀玳殆埭傣黛" },
    { "dan", "丹旦但担单诞胆耽淡弹蛋氮眈疸郸掸聃萏啖惮殚赕亶箪儋澹" },
    { "dang", "当挡荡档党铛凼砀宕垱珰菪裆谠" },
    { "dao", "刀叨导岛到捣倒盗悼祷道稻蹈氘焘捯纛" },
    { "de", "的得德锝嘚" },
    { "deng", "邓灯等登凳瞪蹬戥噔嶝磴镫" },
    { "di", "地低弟抵迪底帝敌递涤笛第堤蒂缔嘀滴氐邸狄诋籴柢荻砥娣谛棣睇碲骶嫡翟镝" },
    { "dian", "电佃甸典店玷垫点掂淀惦奠碘滇殿颠巅坫钿踮靛簟癜癫" },
    { "diao", "刁叼吊钓调掉雕凋铫貂碉鲷" },
    { "die", "迭爹谍跌叠碟蝶垤堞耋喋嗲牒蹀鲽" },
    { "ding", "丁订叮盯钉顶定鼎仃玎疔酊啶铤腚碇锭" },
    { "diu", "丢" },
    { "dong", "东冬动冻栋洞董懂咚侗垌峒氡胨恫鸫胴硐" },
    { "dou", "斗抖豆陡都逗蚪兜痘窦蔸篼" },
    { "du", "杜肚妒毒独度都读堵赌渡督睹镀厾笃阇渎椟犊牍嘟碡黩髑蠹" },
    { "duan", "段断短缎锻端椴煅簖" },
    { "dui", "队对兑堆怼碓镦" },
    { "dun", "吨囤盹钝盾顿敦墩蹲沌炖砘趸惇遁楯礅蹾" },
    { "duo", "夺朵多咄垛哆度舵堕惰跺躲踱剁柁哚铎埵掇裰" },
    { "e", "讹扼俄恶峨饿娥鄂遏鹅愕蛾额噩鳄厄呃轭垩莪屙婀阏谔萼锇腭鹗锷颚" },
    { "en", "恩摁蒽" },
    { "er", "二儿尔耳而贰饵迩洱珥鸸铒" },
    { "fa", "乏发伐法罚阀筏珐垡砝" },
    { "fan", "凡反犯帆返饭泛范矾贩烦番繁翻钒畈梵蕃樊幡璠燔藩蘩" },
    { "fang", "方仿访防坊芳妨纺肪放房枋昉钫舫鲂" },
    { "fei", "飞妃吠非肺肥废沸费匪诽菲啡芾狒淝悱绯斐腓扉痱榧蜚翡霏鲱" },
    { "fen", "分份坟芬吩纷奋氛忿粉焚粪愤汾棻酚偾棼鼢鲼" },
    { "feng", "丰风凤冯讽奉枫封疯峰逢锋蜂缝沣沨砜俸烽葑酆" },
    { "fou", "否缶" },
    { "fu", "夫父付弗伏负妇扶抚芙甫佛附拂咐斧肤服府赴复俘俯浮副辅符袱幅赋傅富辐腹福缚孵腐敷蝠覆讣凫呋孚拊苻茀阜怫绂驸茯罘氟郛祓莩蚨釜麸菔桴趺匐涪跗稃腑蜉鲋滏赙蝮幞黻馥黼" },
    { "ga", "尬尕旮伽呷尜嘎噶" },
    { "gai", "丐改该钙盖溉概陔垓赅" },
    { "gan", "干甘杆肝秆柑竿赶敢感尴橄赣玕旰坩苷矸泔绀酐疳淦澉擀" },
    { "gang", "冈刚杠岗肛纲钢缸港罡戆" },
    { "gao", "告高羔搞膏镐稿糕杲郜诰皋锆缟槔槁睾篙藁" },
    { "ge", "个戈各疙革阁格哥胳鸽搁葛割隔歌仡圪纥虼咯鬲硌铬舸嗝膈骼镉" },
    { "gei", "给" },
    { "gen", "根跟亘艮哏" },
    { "geng", "更庚耕埂耿梗羹哽绠赓鲠" },
    { "gong", "工弓公功巩共贡汞攻供拱宫恭蚣躬肱珙龚觥" },
    { "gou", "勾沟苟构购狗垢钩够佝岣诟枸缑彀媾觏篝鞲" },
    { "gu", "古估谷咕固股沽孤姑故骨顾菇辜雇鼓汩诂呱轱牯鸪罟钴菰梏蛄蛊崮酤鹄觚毂锢痼榖鹘箍鲴臌瞽" },
    { "gua", "瓜卦刮挂褂寡诖剐胍栝鸹聒" },
    { "guai", "拐乖怪夬掴" },
    { "guan", "关观官贯冠馆惯棺管灌罐莞倌掼涫琯盥鳏瓘鹳" },
    { "guang", "广光逛犷咣胱" },
    { "gui", "归轨龟规柜诡贵鬼闺癸桂硅瑰跪圭庋妫匦刿刽炔皈桧傀晷鲑簋鳜" },
    { "gun", "棍滚衮绲辊磙鲧" },
    { "guo", "过果国郭锅裹埚帼馃椁蝈粿虢" },
    { "ha", "哈蛤铪" },
    { "hai", "亥还孩骇海害氦嗨嗐骸醢" },
    { "han", "汉汗旱含罕函捍悍焊涵韩酣喊寒憨撼翰憾邗邯顸菡晗蚶焓颔阚鼾瀚" },
    { "hang", "夯行杭航沆绗珩颃" },
    { "hao", "号好耗浩毫皓豪嚎昊郝蚝蒿嗥貉薅嚆壕濠颢灏" },
    { "he", "禾吓合何呵和河贺荷核盒喝赫褐鹤诃劾曷饸阂盍盉菏涸颌嗬阖翮壑鞨" },
    { "hei", "黑嘿" },
    { "hen", "很狠恨痕" },
    { "heng", "恒哼横衡亨姮桁鸻蘅" },
    { "hong", "弘红宏轰哄虹洪烘鸿讧吽闳泓訇竑蕻薨" },
    { "hou", "后吼厚侯候喉猴逅鲎瘊骺篌齁" },
    { "hu", "互户乎护沪虎呼狐忽弧胡壶核唬葫湖蝴糊囫怙戽烀浒祜笏瓠唿斛惚扈琥猢瑚煳鹕滹槲縠醐觳" },
    { "hua", "化划华花画话哗桦猾滑骅铧" },
    { "huai", "坏怀徊淮槐踝" },
    { "huan", "幻欢还环宦换唤涣患焕痪缓奂郇洹桓浣萑豢漶鲩圜寰缳鹮獾鬟" },
    { "huang", "荒皇恍晃黄凰谎慌惶幌煌蝗簧肓隍遑徨湟潢璜篁蟥鳇" },
    { "hui", "卉汇灰回会讳挥恢诲绘贿悔晦秽惠辉毁慧徽诙茴荟虺咴哕洄浍珲恚烩彗蛔喙翚蕙麾隳蟪" },
    { "hun", "昏荤浑混婚魂诨馄阍溷" },
    { "huo", "火伙或和货活获祸惑霍豁耠嚄镬攉藿嚯蠖" },
    { "ji", "几及己计讥击叽饥记吉圾机肌级纪技极系即忌际妓鸡奇季剂挤急迹济既唧积疾脊继基祭寄寂绩棘集缉辑畸嫉箕稽鲫冀激藉籍玑芨乩岌伎汲矶虮佶诘亟荠笈洎剞觊笄屐姬偈悸戟赍殛戢犄嵇蓟蒺楫跻嵴麂霁鲚暨蕺稷瘠齑畿髻墼羁罽骥" },
    { "jia", "甲加夹价茄佳驾架贾钾家假颊嫁嘉稼郏岬迦珈荚枷胛浃痂戛铗笳袷袈葭跏蛱镓" },
    { "jian", "见尖件奸歼坚间拣肩建艰荐茧柬贱俭剑捡监健舰兼涧检减剪渐践溅鉴键简煎碱箭枧饯牮笕菅笺谏睑锏毽犍腱湔裥缄搛蒹缣戬僭踺鲣鞬蹇謇鞯" },
    { "jiang", "匠江讲降将奖姜桨浆蒋强酱僵缰疆绛豇耩膙犟礓糨" },
    { "jiao", "叫交角侥郊狡饺浇觉娇骄绞校轿较胶教矫脚搅椒焦窖跤剿酵蕉缴礁艽佼茭峤姣铰皎蛟湫敫鲛噍徼鹪藠醮" },
    { "jie", "介节阶戒劫芥杰届姐皆界洁诫结借捷接秸揭街睫解截竭孑讦疖玠劼拮疥蚧桀婕颉喈嗟碣羯" },
    { "jin", "巾仅斤今尽进近劲金津晋紧浸筋禁锦谨襟妗荩浕衿矜烬堇靳缙馑瑾觐槿噤" },
    { "jing", "井劲茎径京净经荆竞竟惊颈敬晶景睛靖静境兢精镜鲸警阱刭肼泾胫痉菁旌婧靓腈粳儆憬璟" },
    { "jiong", "窘炅迥炯扃颎" },
    { "jiu", "九久旧纠臼玖灸究疚韭酒救揪就舅鸠咎赳柩桕阄厩啾鹫鬏" },
    { "ju", "巨句拒局拘具炬沮居驹矩举桔俱剧据菊距惧锯聚橘鞠讵苣苴咀狙莒倨疽掬菹焗琚趄椐锔犋飓蒟榉龃雎裾踞屦遽踽鞫" },
    { "juan", "卷捐倦娟绢眷鹃隽狷涓鄄锩镌蠲" },
    { "jue", "决诀觉绝倔掘崛爵嚼孓抉玦珏桷厥谲撅蕨噘獗橛噱镢蹶矍爝攫" },
    { "jun", "军均君钧俊峻骏菌竣郡捃浚皲麇" },
    { "ka", "卡咖咔喀" },
    { "kai", "开凯揩慨楷忾剀闿恺铠锴" },
    { "kan", "刊坎砍看勘堪槛侃龛戡瞰" },
    { "kang", "亢扛抗炕康慷糠伉" },
    { "kao", "考拷烤铐靠尻栲犒㸆" },
    { "ke", "可壳克坷苛刻咳科客课棵渴颗磕蝌岢珂剋柯轲恪牁疴氪骒颏缂嗑锞稞溘窠瞌髁" },
    { "ken", "肯垦恳啃裉龈" },
    { "keng", "坑吭铿" },
    { "kong", "孔空恐控倥崆箜" },
    { "kou", "口叩扣抠寇眍蔻" },
    { "ku", "库苦枯哭裤窟酷刳绔喾骷" },
    { "kua", "夸垮挎跨侉胯" },
    { "kuai", "会块快筷㧟侩哙狯脍蒯" },
    { "kuan", "宽款髋" },
    { "kuang", "旷狂况矿框眶筐邝匡圹夼诓哐贶诳" },
    { "kui", "亏盔葵馈溃愧魁窥岿奎悝逵匮馗隗揆喹喟愦暌跬睽聩蝰篑夔" },
    { "kun", "困坤昆捆阃琨焜髡锟醌鲲" },
    { "kuo", "扩括阔廓蛞" },
    { "la", "垃拉啦喇腊蜡辣旯剌瘌鞡邋镴" },
    { "lai", "来莱睐赖崃徕涞赉铼濑癞籁" },
    { "lan", "兰拦栏览烂婪揽缆蓝榄滥澜篮懒岚阑罱谰褴斓镧" },
    { "lang", "郎狼浪朗琅廊榔莨阆啷锒稂蒗螂" },
    { "lao", "老劳牢姥捞唠烙涝酪佬栳崂铑痨耢潦醪" },
    { "le", "了乐肋仂叻泐饹鳓" },
    { "lei", "泪类垒勒累雷磊擂蕾耒诔酹嘞嫘缧儡镭羸" },
    { "leng", "冷棱愣崚塄" },
    { "li", "力历厉立礼吏李丽励里利沥例隶荔厘俐莉栗砾哩狸离理梨犁粒雳痢漓璃黎鲤篱苈呖枥疠戾栎郦俪俚疬莅逦砺猁娌骊蛎唳笠粝鹂喱跞詈锂傈蓠蜊溧缡嫠鲡罹篥澧藜醴黧鳢蠡" },
    { "lia", "俩" },
    { "lian", "连怜帘练炼莲恋敛脸联链廉镰奁涟琏梿殓裢楝潋鲢濂蠊" },
    { "liang", "两良亮凉谅辆梁量晾粮粱椋踉魉" },
    { "liao", "了辽疗料聊僚寥撩嘹缭瞭尥钌撂蓼廖獠寮燎鹩镣蹽" },
    { "lie", "列劣咧烈猎裂冽洌埒捩趔躐鬣" },
    { "lin", "邻吝拎林临赁淋琳凛磷鳞躏啉蔺粼嶙遴璘霖辚膦廪檩麟" },
    { "ling", "另令伶灵岭玲铃凌陵聆菱领羚零龄苓呤囹泠瓴棂蛉翎绫祾鲮酃" },
    { "liu", "六刘柳浏留流琉硫馏溜榴瘤绺遛旒骝熘镏镠鎏" },
    { "long", "龙拢垄咙胧聋笼隆窿陇茏泷珑栊砻眬癃" },
    { "lou", "陋娄搂楼漏篓偻蒌喽嵝䁖镂瘘耧蝼髅" },
    { "lu", "卢芦卤庐陆虏炉录赂颅鹿鲁禄碌路露垆泸栌轳胪辂鸬掳舻渌逯鲈箓漉撸辘噜戮橹氇潞璐鹭麓" },
    { "luan", "乱卵峦孪娈栾挛鸾脔滦銮" },
    { "lun", "仑伦论抡沦轮囵纶" },
    { "luo", "罗洛骆络萝啰逻落锣裸箩骡螺泺荦珞猡椤摞雒漯瘰" },
    { "lv", "吕驴侣律虑旅铝率绿氯屡缕滤履闾捋榈膂褛" },
    { "lve", "掠略" },
    { "m", "呣" },
    { "ma", "马吗妈玛码蚂骂麻嘛蟆犸唛嬷" },
    { "mai", "迈买麦卖脉埋劢荬霾" },
    { "man", "埋曼蛮满蔓馒漫慢瞒谩墁幔嫚缦颟螨镘鳗" },
    { "mang", "芒忙盲氓茫莽邙牤硭漭蟒" },
    { "mao", "毛卯矛茂茅冒贸猫帽锚貌芼茆峁牦泖眊昴耄铆旄袤瑁髦瞀蝥懋蟊" },
    { "me", "么" },
    { "mei", "每没玫枚妹昧美眉梅媒媚煤魅霉袂莓郿嵋湄寐楣酶镁鹛" },
    { "men", "门们闷扪焖懑" },
    { "meng", "孟萌梦猛蒙盟锰檬朦虻勐甍蜢艋瞢獴懵蠓艨" },
    { "mi", "米觅泌弥咪迷秘眯密谜蜜靡汨宓祢弭脒猕幂谧嘧醚糜縻麋" },
    { "mian", "免面勉眠绵棉缅丏沔眄娩冕渑湎腼" },
    { "miao", "妙苗庙秒描渺瞄藐杪眇喵缈鹋邈" },
    { "mie", "灭蔑乜咩篾" },
    { "min", "皿民闽悯敏闵抿旻黾岷泯珉缗" },
    { "ming", "名明鸣命冥铭茗酩溟暝瞑螟" },
    { "miu", "谬" },
    { "mo", "末没抹茉沫陌莫摸馍漠寞摹模膜墨摩默磨蘑魔殁秣谟蓦貊嫫靺麽瘼貘耱" },
    { "mou", "某谋牟侔哞眸缪鍪" },
    { "mu", "木目母牡亩沐拇牧姆募墓幕睦慕暮穆仫苜钼毪" },
    { "n", "嗯" },
    { "na", "那呐纳哪钠娜拿捺衲" },
    { "nai", "乃奶奈耐艿氖柰萘鼐" },
    { "nan", "男南难囡赧喃楠腩蝻" },
    { "nang", "囊曩攮囔馕齉" },
    { "nao", "闹挠恼脑瑙呶孬硇铙淖蛲猱" },
    { "ne", "呢讷" },
    { "nei", "内馁" },
    { "nen", "嫩恁" },
    { "neng", "能" },
    { "ni", "尼拟你泥妮逆匿腻溺坭怩昵铌倪旎睨霓鲵" },
    { "nian", "年念捻辗撵碾廿拈埝辇鲇蔫黏" },
    { "niang", "娘酿" },
    { "niao", "鸟尿茑袅脲" },
    { "nie", "捏聂孽臬涅啮嗫镊镍颞蹑蘖" },
    { "nin", "您" },
    { "ning", "宁拧狞泞柠凝佞咛" },
    { "niu", "牛扭纽钮忸妞" },
    { "nong", "农弄浓脓侬哝秾" },
    { "nou", "耨" },
    { "nu", "奴努怒弩孥驽胬" },
    { "nuan", "暖" },
    { "nuo", "挪诺懦糯喏傩搦" },
    { "nv", "女钕衄" },
    { "nve", "疟虐" },
    { "o", "哦喔噢" },
    { "ou", "呕欧殴鸥偶藕讴沤怄瓯𬉼耦" },
    { "pa", "帕爬怕趴啪杷琶葩筢" },
    { "pai", "拍迫派排徘牌湃哌俳" },
    { "pan", "判盼叛畔盘潘攀爿泮袢磐蹒蟠襻" },
    { "pang", "乓庞胖旁螃彷逄雱滂耪" },
    { "pao", "抛刨泡炮袍跑咆狍庖疱匏脬" },
    { "pei", "沛佩胚配陪培赔呸帔旆辔裴醅霈" },
    { "pen", "盆喷" },
    { "peng", "朋砰捧烹彭棚蓬碰鹏澎篷膨抨怦堋椪硼嘭蟛" },
    { "pi", "匹皮批屁坯披疲啤脾辟僻劈譬霹丕圮邳纰枇砒毗蚍铍郫埤淠琵痞睥媲蜱罴噼貔癖鼙" },
    { "pian", "片偏骗篇翩骈胼谝犏蹁" },
    { "piao", "朴票漂飘瓢殍剽嘌嫖缥瞟螵" },
    { "pie", "撇苤瞥" },
    { "pin", "贫拼品聘频牝玭姘嫔颦" },
    { "ping", "平乒评坪苹凭屏瓶萍枰娉鲆" },
    { "po", "坡迫泊泼破婆颇魄叵钋珀䥽笸粕鄱皤" },
    { "pou", "剖抔掊裒" },
    { "pu", "仆扑朴圃浦菩脯葡铺普蒲谱瀑曝匍埔莆溥噗璞氆濮蹼" },
    { "qi", "七乞气岂迄企齐弃汽启其奇妻歧泣祈契砌柒起栖脐凄戚崎骑期欺棋旗漆器鳍亓讫芑屺汔祁圻芪杞岐沏祇俟耆桤颀萁萋畦淇骐绮琪琦葺蛴祺碛锜綦嘁蜞綮蕲槭憩蹊麒" },
    { "qia", "卡洽恰掐拤髂" },
    { "qian", "千欠迁浅牵前钱钳铅乾嵌谦遣签歉潜谴黔仟阡扦芊芡佥钎茜钤虔倩悭掮堑椠愆鹐慊骞搴褰缱" },
    { "qiang", "抢呛枪将腔强墙羌戗炝戕跄羟蜣蔷锵嫱樯镪襁" },
    { "qiao", "巧乔侨俏桥峭悄窍翘跷锹敲撬憔瞧荞诮硗愀劁谯鞒鞘橇樵缲" },
    { "qie", "切且怯窃郄妾挈惬锲箧" },
    { "qin", "芹沁钦侵亲秦琴禽勤寝擒芩吣衾骎揿嗪溱噙檎" },
    { "qing", "庆青顷轻氢倾卿请清情晴蜻擎苘圊氰箐磬檠罄黥" },
    { "qiong", "穷琼邛芎茕穹筇蛩" },
    { "qiu", "仇囚丘求秋球蚯犰虬邱泅俅酋逑赇遒巯楸裘糗鳅鞧" },
    { "qu", "区去曲岖驱取屈娶躯渠趋趣劬朐祛鸲蛆蛐阒蕖觑磲璩龋瞿蘧黢氍癯衢" },
    { "quan", "犬劝权全券泉拳圈痊诠荃畎悛铨绻筌蜷醛鬈颧" },
    { "que", "却缺雀确鹊瘸悫阕阙榷" },
    { "qun", "裙群逡" },
    { "ran", "冉染然燃苒髯" },
    { "rang", "让壤嚷瓤攘禳穰" },
    { "rao", "扰饶绕娆桡" },
    { "re", "热惹" },
    { "ren", "人刃壬仁认任纫韧忍仞轫饪妊纴荏衽葚稔" },
    { "reng", "仍扔" },
    { "ri", "日" },
    { "rong", "冗戎茸荣绒容蓉溶榕熔融狨嵘蝾" },
    { "rou", "肉柔揉蹂糅鞣" },
    { "ru", "入汝如乳辱褥儒蠕茹洳铷蓐溽缛薷嚅濡孺襦" },
    { "ruan", "软阮" },
    { "rui", "锐瑞蕊芮蚋睿蕤" },
    { "run", "闰润" },
    { "ruo", "若弱偌箬" },
    { "sa", "洒萨撒卅仨飒挲靸" },
    { "sai", "腮塞赛噻鳃" },
    { "san", "三伞叁散糁馓" },
    { "sang", "丧桑嗓搡颡" },
    { "sao", "扫搔嫂骚臊埽瘙缫" },
    { "se", "色涩瑟啬铯穑" },
    { "sen", "森" },
    { "seng", "僧" },
    { "sha", "杀沙纱刹砂啥厦傻煞鲨霎莎唼铩痧歃裟" },
    { "shai", "晒筛" },
    { "shan", "山闪杉删单衫陕珊扇善煽擅赡讪汕芟苫疝姗舢剡跚骟鄯潸缮膳嬗膻蟮鳝" },
    { "shang", "上伤尚晌商赏裳垧殇绱觞墒熵" },
    { "shao", "勺少绍捎哨烧梢稍芍邵劭苕睄蛸筲艄韶潲" },
    { "she", "舌设折社舍射涉赦奢蛇摄厍佘赊猞畲慑歙麝" },
    { "shen", "什申伸身沈肾呻审参绅甚神深渗婶慎诜哂胂莘砷谂娠蜃瘆" },
    { "sheng", "升生圣声省牲胜乘盛笙绳甥剩嵊" },
    { "shi", "十士尸什氏示世石史矢失市式师似时识势事侍使饰实试诗视始驶拭拾柿是适食狮蚀施恃室屎逝匙释湿嗜誓仕豕虱贳炻埘莳轼铈舐豉弑湜谥蓍筮奭鲥噬螫" },
    { "shou", "手守收寿受首授售兽瘦狩绶" },
    { "shu", "书术抒束枢述叔树竖殊恕梳庶淑暑赎舒属疏输署蜀鼠数墅漱蔬熟薯曙戍纾沭姝秫倏菽孰黍摅毹腧塾澍" },
    { "shua", "刷耍唰" },
    { "shuai", "帅甩衰摔蟀" },
    { "shuan", "拴栓涮闩" },
    { "shuang", "双爽霜孀" },
    { "shui", "水谁税睡" },
    { "shun", "吮顺瞬舜" },
    { "shuo", "烁说硕妁铄朔搠蒴槊" },
    { "si", "巳四司丝寺死私祀饲思斯肆撕嘶汜兕姒咝泗驷鸶耜笥蛳缌嗣厮锶澌" },
    { "song", "讼宋松送诵耸颂㧐忪怂凇悚菘淞竦嵩" },
    { "sou", "搜嗽艘叟嗖馊溲飕嗾螋擞薮" },
    { "su", "苏诉肃俗素速宿粟酥塑溯夙涑谡嗉稣愫窣僳觫簌" },
    { "suan", "蒜酸算" },
    { "sui", "岁虽祟隋随遂碎隧穗髓荽谇绥眭睢燧濉邃" },
    { "sun", "孙损笋荪狲隼飧榫" },
    { "suo", "所索唆琐梭锁嗦缩唢娑桫睃蓑嗍羧" },
    { "ta", "他它她塔塌踏蹋挞闼趿铊遢溻榻褟獭鳎" },
    { "tai", "太台汰抬苔态胎泰邰肽钛炱酞跆鲐薹" },
    { "tan", "叹坛坦贪炭谈探毯摊痰滩碳谭瘫潭檀坍忐昙钽郯袒覃" },
    { "tang", "汤倘唐烫堂淌棠塘趟躺膛糖饧帑傥搪溏耥瑭嘡樘羰镗螳蹚" },
    { "tao", "讨逃桃套涛陶掏萄淘滔洮绦啕韬饕" },
    { "te", "特忑忒慝" },
    { "teng", "疼腾誊藤熥滕" },
    { "ti", "体屉剃剔涕梯惕替提啼题踢蹄荑倜逖悌绨锑鹈缇醍嚏鳀" },
    { "tian", "天田恬甜添填舔忝殄畋腆湉阗" },
    { "tiao", "条迢挑调跳佻眺笤窕粜蜩髫" },
    { "tie", "帖贴铁萜餮" },
    { "ting", "厅廷听挺亭庭停蜓艇汀町莛烃梃葶婷霆" },
    { "tong", "同彤统捅桐通桶铜筒痛童瞳佟茼恸砼酮嗵僮潼" },
    { "tou", "头投透偷骰" },
    { "tu", "土凸吐秃图兔突徒途涂屠钍荼堍菟" },
    { "tuan", "团抟湍疃" },
    { "tui", "退推蜕颓腿褪煺" },
    { "tun", "屯吞豚臀饨鲀暾" },
    { "tuo", "托驮妥拓拖驼鸵唾脱椭佗陀坨沱柝砣庹酡跎橐鼍" },
    { "wa", "瓦挖哇洼娃袜蛙佤娲" },
    { "wai", "外歪崴" },
    { "wan", "万丸完玩宛弯顽挽晚惋婉皖腕湾碗豌芄纨剜菀脘烷绾琬塆畹蜿" },
    { "wang", "亡王网妄忘汪枉旺往望罔惘辋魍" },
    { "wei", "卫为未伟伪危违苇围位尾纬味委威畏胃萎唯帷偎惟谓尉维喂猬微蔚慰薇魏巍韦圩帏闱沩玮炜洧桅涠诿娓逶隈葳嵬猥渭韪痿煨鲔潍霨" },
    { "wen", "文问吻纹闻蚊紊温稳瘟刎汶雯璺" },
    { "weng", "翁嗡瓮蓊滃" },
    { "wo", "我沃卧涡握窝蜗肟挝莴倭幄渥斡踒龌" },
    { "wu", "无五午勿乌戊务伍污芜巫吾吴呜武物侮诬误屋捂恶悟梧鹉雾蜈舞兀毋圬仵邬坞杌呒迕庑怃忤妩钨唔浯晤牾焐靰铻痦婺骛寤鹜鋈鼯" },
    { "xi", "夕习西吸戏希系昔析细洗牺息席袭徙悉惜喜晰稀犀隙锡溪媳熙熄嘻膝蟋兮汐饩郗郤恓唏奚玺浠觋硒晞铣阋烯淅葸舄翕粞皙禊豨蜥僖屣潟嬉熹樨螅羲窸禧隰檄醯曦" },
    { "xia", "下吓匣侠虾峡狭夏暇辖瞎霞狎柙硖遐瑕罅黠" },
    { "xian", "仙先纤县闲现贤弦限线咸显宪险陷掀衔馅羡献腺嫌鲜苋岘氙冼祆挦籼涎蚬猃娴舷痫鹇酰跣跹锨暹藓燹霰" },
    { "xiang", "乡向享详项巷相响香祥厢象翔湘想像橡箱镶芗饷庠缃飨鲞襄骧" },
    { "xiao", "小孝肖校晓哮笑效消宵萧啸淆硝销箫潇霄嚣枭枵哓骁逍鸮绡崤筱魈" },
    { "xie", "写协邪血些胁泄泻挟卸屑械斜谐谢携歇鞋蝎懈蟹绁偕揳亵渫楔榭撷勰缬薤獬邂廨澥燮瀣躞" },
    { "xin", "心芯辛欣信衅锌新薪馨囟忻昕炘歆鑫" },
    { "xing", "刑行兴形杏幸性姓型省星猩腥醒邢陉荇荥硎悻惺擤" },
    { "xiong", "凶兄匈汹胸雄熊" },
    { "xiu", "朽休秀修羞袖绣锈嗅岫咻庥琇貅馐滫溴髹" },
    { "xu", "戌吁旭许序须叙恤徐畜酗虚绪续絮婿蓄墟需盱诩洫胥顼栩勖媭溆煦蓿嘘魆" },
    { "xuan", "玄轩选炫宣绚悬旋喧渲癣泫眩铉烜谖萱瑄楦暄煊漩璇" },
    { "xue", "穴血学削雪靴薛茓谑踅鳕" },
    { "xun", "训讯旬汛寻迅驯巡询勋逊殉循熏荀荨峋徇洵浔恂珣埙巽鲟窨蕈薰曛醺" },
    { "ya", "丫牙轧亚压讶芽呀押鸦哑鸭崖涯雅衙伢迓岈玡垭娅蚜氩揠睚" },
    { "yan", "厌延严言岩炎沿研砚咽衍艳盐唁殷烟宴验掩焉眼阎淹谚堰雁蜒焰演颜燕檐芫妍奄兖俨彦恹晏胭郾崦偃阉琰筵腌焱湮鄢罨滟酽嫣魇餍谳赝鼹" },
    { "yang", "央扬仰羊阳杨殃养洋样鸯氧秧痒漾旸炀佯疡泱怏徉恙烊蛘鞅" },
    { "yao", "夭尧吆妖肴药要咬钥姚舀窑谣摇遥腰邀耀幺爻杳峣珧窈徭瑶靿鹞繇曜鳐" },
    { "ye", "也业叶页爷冶夜野液椰腋曳邺耶烨揶掖谒靥噎" },
    { "yi", "一乙亿义已艺忆以仪议夷屹伊亦衣异抑医邑役译矣易依怡宜绎蚁贻疫姨倚胰益谊移逸壹椅遗意溢疑毅翼乂弋刈匜圯钇苡呓佚沂诒峄迤佾饴怿祎诣驿轶咦咿弈奕羿挹眙浥悒埸铱猗痍翊翌揖颐肄裔缢蜴旖漪镒熠薏殪螠噫劓翳嶷臆黟癔彝懿" },
    { "yin", "引印因阴吟饮茵荫音姻蚓殷银淫寅隐瘾尹吲茚垠胤洇氤狺訚铟堙喑愔鄞夤霪" },
    { "ying", "迎应英荧映盈莹莺萤营婴硬颖蝇樱影鹦赢鹰茔郢萦瑛颍蓥楹媵滢撄嘤罂缨璎瘿嬴膺瀛" },
    { "yo", "哟唷" },
    { "yong", "用永佣拥咏泳勇涌庸踊甬俑痈邕恿喁蛹雍墉慵颙镛壅臃鳙饔" },
    { "you", "又友尤右由幼有优酉邮佑犹忧油幽诱悠游卣攸呦侑柚囿疣羑宥莠莜莸铀蚰蚴釉鱿猷蝣牖黝鼬" },
    { "yu", "于与予玉迂芋屿宇羽余雨郁鱼育禹狱语浴娱预域欲渔淤隅遇喻御逾渝愉寓裕榆愚愈誉舆豫驭伛聿纡玙欤饫妪妤盂臾禺昱竽俣俞彧圄峪钰狳谀堉萸雩圉庾阈谕揄嵎嵛鹆腴瑜虞觎瘐煜滪蜮毓龉蝓窳燠鹬鬻" },
    { "yuan", "元远园员苑怨院袁原圆鸳冤渊援缘猿源愿沅鸢垣爰垸鼋掾湲媛瑗塬辕箢橼螈" },
    { "yue", "曰月乐约岳阅悦跃越粤刖玥钺樾龠" },
    { "yun", "云匀允孕运陨耘晕酝韵蕴芸狁纭昀郓郧恽殒愠韫氲筠鋆熨赟" },
    { "za", "杂咋砸匝咂臜" },
    { "zai", "仔再在灾哉栽载宰甾崽" },
    { "zan", "咱暂赞昝糌錾簪攒瓒趱" },
    { "zang", "赃脏葬藏奘牂臧" },
    { "zao", "早皂灶枣蚤造凿遭噪澡糟燥藻躁唣璪" },
    { "ze", "则责择泽仄昃迮啧帻笮舴箦赜" },
    { "zei", "贼" },
    { "zen", "怎谮" },
    { "zeng", "增憎赠锃缯甑罾" },
    { "zha", "扎乍诈闸栅眨炸查喳渣榨札拃柞咤砟蚱铡揸楂" },
    { "zhai", "宅债斋窄摘寨瘵" },
    { "zhan", "占斩沾栈战毡盏站展崭粘绽瞻旃湛詹谵蘸" },
    { "zhang", "丈长仗杖帐张账胀涨章掌障彰樟仉嶂幛獐漳璋瘴蟑" },
    { "zhao", "爪召兆找招沼赵昭着朝照罩肇钊诏笊啁棹" },
    { "zhe", "折这者哲浙着蔗遮辙柘辄蛰蜇锗谪赭磔鹧褶" },
    { "zhen", "贞阵针诊枕侦珍振真疹斟震镇圳轸帧胗鸩桢砧畛朕祯赈蓁甄缜榛箴臻" },
    { "zheng", "正争证征郑怔政挣拯狰症睁筝蒸整诤峥钲铮徵" },
    { "zhi", "之支止只汁执芝至旨址志吱纸直枝帜制知侄质肢治织指挚致秩值脂掷职趾窒植殖智滞置稚蜘卮芷豸沚郅帙炙祉栉枳栀峙胝祗咫陟贽桎轾埴鸷痔跖蛭痣骘彘酯雉摭踬踯觯" },
    { "zhong", "中仲众忠肿终钟种重衷盅冢踵螽" },
    { "zhou", "舟州肘咒周宙帚轴洲昼皱粥骤纣诌㤘妯绉荮胄籀" },
    { "zhu", "主朱竹助住拄贮注驻柱祝珠株逐烛诸著蛀猪煮蛛铸筑嘱瞩伫苎杼邾竺侏诛茱炷洙铢渚瘃翥槠箸潴麈躅" },
    { "zhua", "抓" },
    { "zhuai", "拽" },
    { "zhuan", "专转砖赚撰䏝啭颛篆馔" },
    { "zhuang", "壮妆庄状桩装撞" },
    { "zhui", "坠追缀锥赘骓惴缒" },
    { "zhun", "准谆肫" },
    { "zhuo", "灼拙茁卓浊捉酌桌啄着斫倬浞诼棁涿䦃擢濯镯" },
    { "zi", "子自字姊咨姿籽兹资紫滋孜秭恣梓眦渍淄缁辎嗞嵫孳趑訾锱滓龇髭鲻" },
    { "zong", "纵宗总综棕踪疭偬粽鬃" },
    { "zou", "走奏揍邹诹陬" },
    { "zu", "足阻卒组祖租族诅俎镞" },
    { "zuan", "钻缵纂攥躜" },
    { "zui", "最罪醉嘴蕞" },
    { "zun", "尊遵撙樽鳟" },
    { "zuo", "左佐作坐昨座做琢怍胙祚唑捽" },
    {NULL, NULL}
};
#endif


/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/
lv_obj_t * lv_ime_pinyin_create(lv_obj_t * parent)
{
    LV_LOG_INFO("begin");
    lv_obj_t * obj = lv_obj_class_create_obj(MY_CLASS, parent);
    lv_obj_class_init_obj(obj);
    return obj;
}


/*=====================
 * Setter functions
 *====================*/

/**
 * Set the keyboard of Pinyin input method.
 * @param obj  pointer to a Pinyin input method object
 * @param dict pointer to a Pinyin input method keyboard
 */
void lv_ime_pinyin_set_keyboard(lv_obj_t * obj, lv_obj_t * kb)
{
    if(kb) {
        LV_ASSERT_OBJ(kb, &lv_keyboard_class);
    }

    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    pinyin_ime->kb = kb;
    lv_obj_add_event_cb(pinyin_ime->kb, lv_ime_pinyin_kb_event, LV_EVENT_VALUE_CHANGED, obj);
    lv_obj_align_to(pinyin_ime->cand_panel, pinyin_ime->kb, LV_ALIGN_OUT_TOP_MID, 0, 0);
}

/**
 * Set the dictionary of Pinyin input method.
 * @param obj  pointer to a Pinyin input method object
 * @param dict pointer to a Pinyin input method dictionary
 */
void lv_ime_pinyin_set_dict(lv_obj_t * obj, lv_pinyin_dict_t * dict)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);

    init_pinyin_dict(obj, dict);
}

/**
 * Set mode, 26-key input(k26) or 9-key input(k9).
 * @param obj  pointer to a Pinyin input method object
 * @param mode   the mode from 'lv_keyboard_mode_t'
 */
void lv_ime_pinyin_set_mode(lv_obj_t * obj, lv_ime_pinyin_mode_t mode)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    LV_ASSERT_OBJ(pinyin_ime->kb, &lv_keyboard_class);

    pinyin_ime->mode = mode;

#if LV_IME_PINYIN_USE_K9_MODE
    if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K9) {
        pinyin_k9_init_data(obj);
        lv_keyboard_set_map(pinyin_ime->kb, LV_KEYBOARD_MODE_USER_1, (const char *)lv_btnm_def_pinyin_k9_map,
                            (const)default_kb_ctrl_k9_map);
        lv_keyboard_set_mode(pinyin_ime->kb, LV_KEYBOARD_MODE_USER_1);
    }
#endif
}

/*=====================
 * Getter functions
 *====================*/

/**
 * Set the dictionary of Pinyin input method.
 * @param obj  pointer to a Pinyin IME object
 * @return     pointer to the Pinyin IME keyboard
 */
lv_obj_t * lv_ime_pinyin_get_kb(lv_obj_t * obj)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    return pinyin_ime->kb;
}

/**
 * Set the dictionary of Pinyin input method.
 * @param obj  pointer to a Pinyin input method object
 * @return     pointer to the Pinyin input method candidate panel
 */
lv_obj_t * lv_ime_pinyin_get_cand_panel(lv_obj_t * obj)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    return pinyin_ime->cand_panel;
}

/**
 * Set the dictionary of Pinyin input method.
 * @param obj  pointer to a Pinyin input method object
 * @return     pointer to the Pinyin input method dictionary
 */
lv_pinyin_dict_t * lv_ime_pinyin_get_dict(lv_obj_t * obj)
{
    LV_ASSERT_OBJ(obj, MY_CLASS);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    return pinyin_ime->dict;
}

/*=====================
 * Other functions
 *====================*/

/**********************
 *   STATIC FUNCTIONS
 **********************/

static void lv_ime_pinyin_constructor(const lv_obj_class_t * class_p, lv_obj_t * obj)
{
    LV_UNUSED(class_p);
    LV_TRACE_OBJ_CREATE("begin");

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    uint16_t py_str_i = 0;
    uint16_t btnm_i = 0;
    for(btnm_i = 0; btnm_i < (LV_IME_PINYIN_CAND_TEXT_NUM + 3); btnm_i++) {
        if(btnm_i == 0) {
            lv_btnm_def_pinyin_sel_map[btnm_i] = "<";
        }
        else if(btnm_i == (LV_IME_PINYIN_CAND_TEXT_NUM + 1)) {
            lv_btnm_def_pinyin_sel_map[btnm_i] = ">";
        }
        else if(btnm_i == (LV_IME_PINYIN_CAND_TEXT_NUM + 2)) {
            lv_btnm_def_pinyin_sel_map[btnm_i] = "";
        }
        else {
            lv_pinyin_cand_str[py_str_i][0] = ' ';
            lv_btnm_def_pinyin_sel_map[btnm_i] = lv_pinyin_cand_str[py_str_i];
            py_str_i++;
        }
    }

    pinyin_ime->mode = LV_IME_PINYIN_MODE_K26;
    pinyin_ime->py_page = 0;
    pinyin_ime->ta_count = 0;
    pinyin_ime->cand_num = 0;
    lv_memset_00(pinyin_ime->input_char, sizeof(pinyin_ime->input_char));
    lv_memset_00(pinyin_ime->py_num, sizeof(pinyin_ime->py_num));
    lv_memset_00(pinyin_ime->py_pos, sizeof(pinyin_ime->py_pos));

    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);

    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(55));
    lv_obj_align(obj, LV_ALIGN_BOTTOM_MID, 0, 0);

#if LV_IME_PINYIN_USE_DEFAULT_DICT
    init_pinyin_dict(obj, lv_ime_pinyin_def_dict);
#endif

    /* Init pinyin_ime->cand_panel */
    pinyin_ime->cand_panel = lv_btnmatrix_create(lv_scr_act());
    lv_btnmatrix_set_map(pinyin_ime->cand_panel, (const char **)lv_btnm_def_pinyin_sel_map);
    lv_obj_set_size(pinyin_ime->cand_panel, LV_PCT(100), LV_PCT(5));
    lv_obj_add_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_HIDDEN);

    lv_btnmatrix_set_one_checked(pinyin_ime->cand_panel, true);
    lv_obj_clear_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_CLICK_FOCUSABLE);

    /* Set cand_panel style*/
    // Default style
    lv_obj_set_style_bg_opa(pinyin_ime->cand_panel, LV_OPA_0, 0);
    lv_obj_set_style_border_width(pinyin_ime->cand_panel, 0, 0);
    lv_obj_set_style_pad_all(pinyin_ime->cand_panel, 8, 0);
    lv_obj_set_style_pad_gap(pinyin_ime->cand_panel, 0, 0);
    lv_obj_set_style_radius(pinyin_ime->cand_panel, 0, 0);
    lv_obj_set_style_pad_gap(pinyin_ime->cand_panel, 0, 0);
    lv_obj_set_style_base_dir(pinyin_ime->cand_panel, LV_BASE_DIR_LTR, 0);

    // LV_PART_ITEMS style
    lv_obj_set_style_radius(pinyin_ime->cand_panel, 12, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(pinyin_ime->cand_panel, lv_color_white(), LV_PART_ITEMS);
    lv_obj_set_style_bg_opa(pinyin_ime->cand_panel, LV_OPA_0, LV_PART_ITEMS);
    lv_obj_set_style_shadow_opa(pinyin_ime->cand_panel, LV_OPA_0, LV_PART_ITEMS);

    // LV_PART_ITEMS | LV_STATE_PRESSED style
    lv_obj_set_style_bg_opa(pinyin_ime->cand_panel, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(pinyin_ime->cand_panel, lv_color_white(), LV_PART_ITEMS | LV_STATE_PRESSED);

    /* event handler */
    lv_obj_add_event_cb(pinyin_ime->cand_panel, lv_ime_pinyin_cand_panel_event, LV_EVENT_VALUE_CHANGED, obj);
    lv_obj_add_event_cb(obj, lv_ime_pinyin_style_change_event, LV_EVENT_STYLE_CHANGED, NULL);

#if LV_IME_PINYIN_USE_K9_MODE
    pinyin_ime->k9_input_str_len = 0;
    pinyin_ime->k9_py_ll_pos = 0;
    pinyin_ime->k9_legal_py_count = 0;
    lv_memset_00(pinyin_ime->k9_input_str, LV_IME_PINYIN_K9_MAX_INPUT);

    pinyin_k9_init_data(obj);

    _lv_ll_init(&(pinyin_ime->k9_legal_py_ll), sizeof(ime_pinyin_k9_py_str_t));
#endif
}


static void lv_ime_pinyin_destructor(const lv_obj_class_t * class_p, lv_obj_t * obj)
{
    LV_UNUSED(class_p);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    if(lv_obj_is_valid(pinyin_ime->kb))
        lv_obj_del(pinyin_ime->kb);

    if(lv_obj_is_valid(pinyin_ime->cand_panel))
        lv_obj_del(pinyin_ime->cand_panel);
}


static void lv_ime_pinyin_kb_event(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * kb = lv_event_get_target(e);
    lv_obj_t * obj = lv_event_get_user_data(e);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

#if LV_IME_PINYIN_USE_K9_MODE
    static const char * k9_py_map[8] = {"abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz"};
#endif

    if(code == LV_EVENT_VALUE_CHANGED) {
        uint16_t btn_id  = lv_btnmatrix_get_selected_btn(kb);
        if(btn_id == LV_BTNMATRIX_BTN_NONE) return;

        const char * txt = lv_btnmatrix_get_btn_text(kb, lv_btnmatrix_get_selected_btn(kb));
        if(txt == NULL) return;

#if LV_IME_PINYIN_USE_K9_MODE
        if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K9) {
            lv_obj_t * ta = lv_keyboard_get_textarea(pinyin_ime->kb);
            uint16_t tmp_btn_str_len = strlen(pinyin_ime->input_char);
            if((btn_id >= 16) && (tmp_btn_str_len > 0) && (btn_id < (16 + LV_IME_PINYIN_K9_CAND_TEXT_NUM))) {
                tmp_btn_str_len = strlen(pinyin_ime->input_char);
                lv_memset_00(pinyin_ime->input_char, sizeof(pinyin_ime->input_char));
                strcat(pinyin_ime->input_char, txt);
                pinyin_input_proc(obj);

                for(int index = 0; index < (pinyin_ime->ta_count + tmp_btn_str_len); index++) {
                    lv_textarea_del_char(ta);
                }

                pinyin_ime->ta_count = tmp_btn_str_len;
                pinyin_ime->k9_input_str_len = tmp_btn_str_len;
                lv_textarea_add_text(ta, pinyin_ime->input_char);

                return;
            }
        }
#endif

        if(strcmp(txt, "Enter") == 0 || strcmp(txt, LV_SYMBOL_NEW_LINE) == 0) {
            pinyin_ime_clear_data(obj);
            lv_obj_add_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_HIDDEN);
        }
        else if(strcmp(txt, LV_SYMBOL_BACKSPACE) == 0) {
            // del input char
            if(pinyin_ime->ta_count > 0) {
                if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K26)
                    pinyin_ime->input_char[pinyin_ime->ta_count - 1] = '\0';
#if LV_IME_PINYIN_USE_K9_MODE
                else
                    pinyin_ime->k9_input_str[pinyin_ime->ta_count - 1] = '\0';
#endif

                pinyin_ime->ta_count = pinyin_ime->ta_count - 1;
                if(pinyin_ime->ta_count <= 0) {
                    lv_obj_add_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_HIDDEN);
#if LV_IME_PINYIN_USE_K9_MODE
                    lv_memset_00(lv_pinyin_k9_cand_str, sizeof(lv_pinyin_k9_cand_str));
                    strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM], LV_SYMBOL_RIGHT"\0");
                    strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 1], "\0");
#endif
                }
                else if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K26) {
                    pinyin_input_proc(obj);
                }
#if LV_IME_PINYIN_USE_K9_MODE
                else if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K9) {
                    pinyin_ime->k9_input_str_len = strlen(pinyin_ime->input_char) - 1;
                    pinyin_k9_get_legal_py(obj, pinyin_ime->k9_input_str, k9_py_map);
                    pinyin_k9_fill_cand(obj);
                    pinyin_input_proc(obj);
                }
#endif
            }
        }
        else if((strcmp(txt, "ABC") == 0) || (strcmp(txt, "abc") == 0) || (strcmp(txt, "1#") == 0)) {
            pinyin_ime->ta_count = 0;
            lv_memset_00(pinyin_ime->input_char, sizeof(pinyin_ime->input_char));
            return;
        }
        else if(strcmp(txt, LV_SYMBOL_KEYBOARD) == 0) {
            if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K26) {
                lv_ime_pinyin_set_mode((lv_obj_t *)pinyin_ime, LV_IME_PINYIN_MODE_K9);
            }
            else {
                lv_ime_pinyin_set_mode((lv_obj_t *)pinyin_ime, LV_IME_PINYIN_MODE_K26);
                lv_keyboard_set_mode(pinyin_ime->kb, LV_KEYBOARD_MODE_TEXT_LOWER);
            }
            pinyin_ime_clear_data(obj);
        }
        else if(strcmp(txt, LV_SYMBOL_OK) == 0) {
            pinyin_ime_clear_data(obj);
        }
        else if((pinyin_ime->mode == LV_IME_PINYIN_MODE_K26) && ((txt[0] >= 'a' && txt[0] <= 'z') || (txt[0] >= 'A' &&
                                                                                                      txt[0] <= 'Z'))) {
            strcat(pinyin_ime->input_char, txt);
            pinyin_input_proc(obj);
            pinyin_ime->ta_count++;
        }
#if LV_IME_PINYIN_USE_K9_MODE
        else if((pinyin_ime->mode == LV_IME_PINYIN_MODE_K9) && (txt[0] >= 'a' && txt[0] <= 'z')) {
            for(uint16_t i = 0; i < 8; i++) {
                if((strcmp(txt, k9_py_map[i]) == 0) || (strcmp(txt, "abc ") == 0)) {
                    if(strcmp(txt, "abc ") == 0)    pinyin_ime->k9_input_str_len += strlen(k9_py_map[i]) + 1;
                    else                            pinyin_ime->k9_input_str_len += strlen(k9_py_map[i]);
                    pinyin_ime->k9_input_str[pinyin_ime->ta_count] = 50 + i;

                    break;
                }
            }
            pinyin_k9_get_legal_py(obj, pinyin_ime->k9_input_str, k9_py_map);
            pinyin_k9_fill_cand(obj);
            pinyin_input_proc(obj);
        }
        else if(strcmp(txt, LV_SYMBOL_LEFT) == 0) {
            pinyin_k9_cand_page_proc(obj, 0);
        }
        else if(strcmp(txt, LV_SYMBOL_RIGHT) == 0) {
            pinyin_k9_cand_page_proc(obj, 1);
        }
#endif
    }
}


static void lv_ime_pinyin_cand_panel_event(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * cand_panel = lv_event_get_target(e);
    lv_obj_t * obj = (lv_obj_t *)lv_event_get_user_data(e);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    if(code == LV_EVENT_VALUE_CHANGED) {
        uint32_t id = lv_btnmatrix_get_selected_btn(cand_panel);
        if(id == 0) {
            pinyin_page_proc(obj, 0);
            return;
        }
        if(id == (LV_IME_PINYIN_CAND_TEXT_NUM + 1)) {
            pinyin_page_proc(obj, 1);
            return;
        }

        const char * txt = lv_btnmatrix_get_btn_text(cand_panel, id);
        lv_obj_t * ta = lv_keyboard_get_textarea(pinyin_ime->kb);
        uint16_t index = 0;
        for(index = 0; index < pinyin_ime->ta_count; index++)
            lv_textarea_del_char(ta);

        lv_textarea_add_text(ta, txt);

        pinyin_ime_clear_data(obj);
    }
}


static void pinyin_input_proc(lv_obj_t * obj)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    pinyin_ime->cand_str = pinyin_search_matching(obj, pinyin_ime->input_char, &pinyin_ime->cand_num);
    if(pinyin_ime->cand_str == NULL) {
        return;
    }

    pinyin_ime->py_page = 0;

    for(uint8_t i = 0; i < LV_IME_PINYIN_CAND_TEXT_NUM; i++) {
        memset(lv_pinyin_cand_str[i], 0x00, sizeof(lv_pinyin_cand_str[i]));
        lv_pinyin_cand_str[i][0] = ' ';
    }

    // fill buf
    for(uint8_t i = 0; (i < pinyin_ime->cand_num && i < LV_IME_PINYIN_CAND_TEXT_NUM); i++) {
        for(uint8_t j = 0; j < 3; j++) {
            lv_pinyin_cand_str[i][j] = pinyin_ime->cand_str[i * 3 + j];
        }
    }

    lv_obj_clear_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_HIDDEN);
}

static void pinyin_page_proc(lv_obj_t * obj, uint16_t dir)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;
    uint16_t page_num = pinyin_ime->cand_num / LV_IME_PINYIN_CAND_TEXT_NUM;
    uint16_t sur = pinyin_ime->cand_num % LV_IME_PINYIN_CAND_TEXT_NUM;

    if(dir == 0) {
        if(pinyin_ime->py_page) {
            pinyin_ime->py_page--;
        }
    }
    else {
        if(sur == 0) {
            page_num -= 1;
        }
        if(pinyin_ime->py_page < page_num) {
            pinyin_ime->py_page++;
        }
        else return;
    }

    for(uint8_t i = 0; i < LV_IME_PINYIN_CAND_TEXT_NUM; i++) {
        memset(lv_pinyin_cand_str[i], 0x00, sizeof(lv_pinyin_cand_str[i]));
        lv_pinyin_cand_str[i][0] = ' ';
    }

    // fill buf
    uint16_t offset = pinyin_ime->py_page * (3 * LV_IME_PINYIN_CAND_TEXT_NUM);
    for(uint8_t i = 0; (i < pinyin_ime->cand_num && i < LV_IME_PINYIN_CAND_TEXT_NUM); i++) {
        if((sur > 0) && (pinyin_ime->py_page == page_num)) {
            if(i > sur)
                break;
        }
        for(uint8_t j = 0; j < 3; j++) {
            lv_pinyin_cand_str[i][j] = pinyin_ime->cand_str[offset + (i * 3) + j];
        }
    }
}


static void lv_ime_pinyin_style_change_event(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = lv_event_get_target(e);

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    if(code == LV_EVENT_STYLE_CHANGED) {
        const lv_font_t * font = lv_obj_get_style_text_font(obj, LV_PART_MAIN);
        lv_obj_set_style_text_font(pinyin_ime->cand_panel, font, 0);
    }
}


static void init_pinyin_dict(lv_obj_t * obj, lv_pinyin_dict_t * dict)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    // 先清空所有索引，避免残留脏数据
    lv_memset_00(pinyin_ime->py_num, sizeof(pinyin_ime->py_num));
    lv_memset_00(pinyin_ime->py_pos, sizeof(pinyin_ime->py_pos));

    char current_first = 'a';
    uint16_t total_offset = 0;
    uint16_t count = 0;
    uint16_t i;

    pinyin_ime->dict = dict;

    // 遍历字典，构建a-z首字母的 起始位置(py_pos) 和 条目数(py_num)
    for (i = 0; ; i++) {
        if (dict[i].py == NULL || dict[i].py_mb == NULL) {
            // 处理最后一个首字母的计数
            if (current_first >= 'a' && current_first <= 'z') {
                uint8_t idx = current_first - 'a';
                pinyin_ime->py_num[idx] = count;
            }
            break;
        }

        char first = dict[i].py[0];
        if (first < 'a' || first > 'z') {
            // 跳过非法首字母（如空串）
            continue;
        }

        if (first == current_first) {
            count++;
        } else {
            // 上一个首字母结束，保存计数和偏移
            uint8_t prev_idx = current_first - 'a';
            pinyin_ime->py_num[prev_idx] = count;
            // 当前新首字母的起始偏移 = 累计总数
            uint8_t curr_idx = first - 'a';
            pinyin_ime->py_pos[curr_idx] = total_offset + count;

            current_first = first;
            total_offset += count;
            count = 1;
        }
    }
}


static char * pinyin_search_matching(lv_obj_t * obj, char * py_str, uint16_t * cand_num)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    lv_pinyin_dict_t * cpHZ;
    uint8_t index, len = 0, offset;
    volatile uint8_t count = 0;

    if(*py_str == '\0')    return NULL;
    if(*py_str == 'i')     return NULL;
    if(*py_str == 'u')     return NULL;
    if(*py_str == 'v')     return NULL;

    offset = py_str[0] - 'a';
    len = strlen(py_str);

    cpHZ  = &pinyin_ime->dict[pinyin_ime->py_pos[offset]];
    count = pinyin_ime->py_num[offset];

    while(count--) {
        for(index = 0; index < len; index++) {
            if(*(py_str + index) != *((cpHZ->py) + index)) {
                break;
            }
        }

        // perfect match
        if(len == 1 || index == len) {
            // The Chinese character in UTF-8 encoding format is 3 bytes
            * cand_num = strlen((const char *)(cpHZ->py_mb)) / 3;
            return (char *)(cpHZ->py_mb);
        }
        cpHZ++;
    }
    return NULL;
}

static void pinyin_ime_clear_data(lv_obj_t * obj)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;


#if LV_IME_PINYIN_USE_K9_MODE
    if(pinyin_ime->mode == LV_IME_PINYIN_MODE_K9) {
        pinyin_ime->k9_input_str_len = 0;
        pinyin_ime->k9_py_ll_pos = 0;
        pinyin_ime->k9_legal_py_count = 0;
        lv_memset_00(pinyin_ime->k9_input_str,  LV_IME_PINYIN_K9_MAX_INPUT);
        lv_memset_00(lv_pinyin_k9_cand_str, sizeof(lv_pinyin_k9_cand_str));
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM], LV_SYMBOL_RIGHT"\0");
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 1], "\0");
    }
#endif

    pinyin_ime->ta_count = 0;
    lv_memset_00(lv_pinyin_cand_str, (sizeof(lv_pinyin_cand_str)));
    lv_memset_00(pinyin_ime->input_char, sizeof(pinyin_ime->input_char));

    lv_obj_add_flag(pinyin_ime->cand_panel, LV_OBJ_FLAG_HIDDEN);
}


#if LV_IME_PINYIN_USE_K9_MODE
static void pinyin_k9_init_data(lv_obj_t * obj)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    uint16_t py_str_i = 0;
    uint16_t btnm_i = 0;
    for(btnm_i = 19; btnm_i < (LV_IME_PINYIN_K9_CAND_TEXT_NUM + 21); btnm_i++) {
        if(py_str_i == LV_IME_PINYIN_K9_CAND_TEXT_NUM) {
            strcpy(lv_pinyin_k9_cand_str[py_str_i], LV_SYMBOL_RIGHT"\0");
        }
        else if(py_str_i == LV_IME_PINYIN_K9_CAND_TEXT_NUM + 1) {
            strcpy(lv_pinyin_k9_cand_str[py_str_i], "\0");
        }
        else {
            strcpy(lv_pinyin_k9_cand_str[py_str_i], " \0");
        }

        lv_btnm_def_pinyin_k9_map[btnm_i] = lv_pinyin_k9_cand_str[py_str_i];
        py_str_i++;
    }

    default_kb_ctrl_k9_map[0]  = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[4]  = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[5]  = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[9]  = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[10] = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[14] = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[15] = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
    default_kb_ctrl_k9_map[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 16] = LV_KEYBOARD_CTRL_BTN_FLAGS | 1;
}

static void pinyin_k9_get_legal_py(lv_obj_t * obj, char * k9_input, const char * py9_map[])
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    uint16_t len = strlen(k9_input);

    if((len == 0) || (len >= LV_IME_PINYIN_K9_MAX_INPUT)) {
        return;
    }

    char py_comp[LV_IME_PINYIN_K9_MAX_INPUT] = {0};
    int mark[LV_IME_PINYIN_K9_MAX_INPUT] = {0};
    int index = 0;
    int flag = 0;
    int count = 0;

    uint32_t ll_len = 0;
    ime_pinyin_k9_py_str_t * ll_index = NULL;

    ll_len = _lv_ll_get_len(&pinyin_ime->k9_legal_py_ll);
    ll_index = _lv_ll_get_head(&pinyin_ime->k9_legal_py_ll);

    while(index != -1) {
        if(index == len) {
            if(pinyin_k9_is_valid_py(obj, py_comp)) {
                if((count >= ll_len) || (ll_len == 0)) {
                    ll_index = _lv_ll_ins_tail(&pinyin_ime->k9_legal_py_ll);
                    strcpy(ll_index->py_str, py_comp);
                }
                else if((count < ll_len)) {
                    strcpy(ll_index->py_str, py_comp);
                    ll_index = _lv_ll_get_next(&pinyin_ime->k9_legal_py_ll, ll_index);
                }
                count++;
            }
            index--;
        }
        else {
            flag = mark[index];
            if(flag < strlen(py9_map[k9_input[index] - '2'])) {
                py_comp[index] = py9_map[k9_input[index] - '2'][flag];
                mark[index] = mark[index] + 1;
                index++;
            }
            else {
                mark[index] = 0;
                index--;
            }
        }
    }

    if(count > 0) {
        pinyin_ime->ta_count++;
        pinyin_ime->k9_legal_py_count = count;
    }
}


/*true: visible; false: not visible*/
static bool pinyin_k9_is_valid_py(lv_obj_t * obj, char * py_str)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    lv_pinyin_dict_t * cpHZ = NULL;
    uint8_t index = 0, len = 0, offset = 0;
    uint16_t ret = 1;
    volatile uint8_t count = 0;

    if(*py_str == '\0')    return false;
    if(*py_str == 'i')     return false;
    if(*py_str == 'u')     return false;
    if(*py_str == 'v')     return false;

    offset = py_str[0] - 'a';
    len = strlen(py_str);

    cpHZ  = &pinyin_ime->dict[pinyin_ime->py_pos[offset]];
    count = pinyin_ime->py_num[offset];

    while(count--) {
        for(index = 0; index < len; index++) {
            if(*(py_str + index) != *((cpHZ->py) + index)) {
                break;
            }
        }

        // perfect match
        if(len == 1 || index == len) {
            return true;
        }
        cpHZ++;
    }
    return false;
}


static void pinyin_k9_fill_cand(lv_obj_t * obj)
{
    static uint16_t len = 0;
    uint16_t index = 0, tmp_len = 0;
    ime_pinyin_k9_py_str_t * ll_index = NULL;

    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    tmp_len = pinyin_ime->k9_legal_py_count;

    if(tmp_len != len) {
        lv_memset_00(lv_pinyin_k9_cand_str, sizeof(lv_pinyin_k9_cand_str));
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM], LV_SYMBOL_RIGHT"\0");
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 1], "\0");
        len = tmp_len;
    }

    ll_index = _lv_ll_get_head(&pinyin_ime->k9_legal_py_ll);
    strcpy(pinyin_ime->input_char, ll_index->py_str);
    while(ll_index) {
        if((index >= LV_IME_PINYIN_K9_CAND_TEXT_NUM) || \
           (index >= pinyin_ime->k9_legal_py_count))
            break;

        strcpy(lv_pinyin_k9_cand_str[index], ll_index->py_str);
        ll_index = _lv_ll_get_next(&pinyin_ime->k9_legal_py_ll, ll_index); /*Find the next list*/
        index++;
    }
    pinyin_ime->k9_py_ll_pos = index;

    lv_obj_t * ta = lv_keyboard_get_textarea(pinyin_ime->kb);
    for(index = 0; index < pinyin_ime->k9_input_str_len; index++) {
        lv_textarea_del_char(ta);
    }
    pinyin_ime->k9_input_str_len = strlen(pinyin_ime->input_char);
    lv_textarea_add_text(ta, pinyin_ime->input_char);
}


static void pinyin_k9_cand_page_proc(lv_obj_t * obj, uint16_t dir)
{
    lv_ime_pinyin_t * pinyin_ime = (lv_ime_pinyin_t *)obj;

    lv_obj_t * ta = lv_keyboard_get_textarea(pinyin_ime->kb);
    uint16_t ll_len =  _lv_ll_get_len(&pinyin_ime->k9_legal_py_ll);

    if((ll_len > LV_IME_PINYIN_K9_CAND_TEXT_NUM) && (pinyin_ime->k9_legal_py_count > LV_IME_PINYIN_K9_CAND_TEXT_NUM)) {
        ime_pinyin_k9_py_str_t * ll_index = NULL;
        uint16_t tmp_btn_str_len = 0;
        int count = 0;

        ll_index = _lv_ll_get_head(&pinyin_ime->k9_legal_py_ll);
        while(ll_index) {
            if(count >= pinyin_ime->k9_py_ll_pos)   break;

            ll_index = _lv_ll_get_next(&pinyin_ime->k9_legal_py_ll, ll_index); /*Find the next list*/
            count++;
        }

        if((NULL == ll_index) && (dir == 1))   return;

        lv_memset_00(lv_pinyin_k9_cand_str, sizeof(lv_pinyin_k9_cand_str));
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM], LV_SYMBOL_RIGHT"\0");
        strcpy(lv_pinyin_k9_cand_str[LV_IME_PINYIN_K9_CAND_TEXT_NUM + 1], "\0");

        // next page
        if(dir == 1) {
            count = 0;
            while(ll_index) {
                if(count >= (LV_IME_PINYIN_K9_CAND_TEXT_NUM - 1))
                    break;

                strcpy(lv_pinyin_k9_cand_str[count], ll_index->py_str);
                ll_index = _lv_ll_get_next(&pinyin_ime->k9_legal_py_ll, ll_index); /*Find the next list*/
                count++;
            }
            pinyin_ime->k9_py_ll_pos += count - 1;

        }
        // previous page
        else {
            count = LV_IME_PINYIN_K9_CAND_TEXT_NUM - 1;
            ll_index = _lv_ll_get_prev(&pinyin_ime->k9_legal_py_ll, ll_index);
            while(ll_index) {
                if(count < 0)  break;

                strcpy(lv_pinyin_k9_cand_str[count], ll_index->py_str);
                ll_index = _lv_ll_get_prev(&pinyin_ime->k9_legal_py_ll, ll_index); /*Find the previous list*/
                count--;
            }

            if(pinyin_ime->k9_py_ll_pos > LV_IME_PINYIN_K9_CAND_TEXT_NUM)
                pinyin_ime->k9_py_ll_pos -= 1;
        }

        lv_textarea_set_cursor_pos(ta, LV_TEXTAREA_CURSOR_LAST);
    }
}

#endif  /*LV_IME_PINYIN_USE_K9_MODE*/

#endif  /*LV_USE_IME_PINYIN*/
