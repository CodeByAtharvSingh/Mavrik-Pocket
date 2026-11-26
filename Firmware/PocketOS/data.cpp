#include "data.h"
#include "art.h"

#include <algorithm>
#include <stdio.h>

namespace data {

std::vector<Media> M;
Album ALB[NALB] = {
  {"Salt & Static", "Harbor Lights", 2025, "Indie", {}},
  {"Neon Orchard", "Juno Park", 2026, "Pop", {}},
  {"Slow Weather", "The Quiet Hours", 2024, "Ambient", {}},
  {"Paper Satellites", "Mira Sol", 2025, "Electronic", {}},
  {"Glasshouse", "Ode to Mono", 2023, "Alternative", {}},
  {"Night Drive Tapes", "Kilometre", 2026, "Electronic", {}},
  {"Golden Hour Club", "Saffron Avenue", 2025, "Soul", {}},
  {"Undertow", "Harbor Lights", 2023, "Indie", {}},
  {"Small Victories", "Juno Park", 2024, "Pop", {}},
  {"Fieldnotes", "Elm & Ash", 2024, "Folk", {}},
  {"Polaroid Summer", "Saffron Avenue", 2026, "Soul", {}},
  {"Blue Room Sessions", "Theo Laurent Trio", 2022, "Jazz", {}},
};
Show PODS[NPOD] = {
  {"The Long Exposure", "with Nadia Brooks", {}},
  {"Small Talk, Big Ideas", "with Dev and Mara", {}},
  {"Made by Hand", "with Tomás Reyes", {}},
};
Book BOOKS[NBOOK] = {
  {"The Lighthouse Almanac", "Iris Calder", {}},
  {"Notes on Quiet", "Samuel Okafor", {}},
};
const Station STATIONS[NST] = {
  {"Lo-Fi Lane", "Chill beats · Pune", {"Rainy window session", "Study hour, no talking", "Late chai mix"}},
  {"Monsoon FM", "Indian indie · Mumbai", {"New releases from the city", "Bedroom producers hour", "Acoustic Sunday"}},
  {"Raag Morning", "Hindustani classical · Varanasi", {"Raag Bhairav, sitar", "Morning bansuri", "Tabla solo, live"}},
  {"Old Gold", "Retro Bollywood · Delhi", {"Seventies duets", "Melodies after midnight", "Request hour"}},
  {"Night Owl Jazz", "Jazz · New Orleans", {"Piano trios after dark", "Brass on the corner", "Ballads for the drive"}},
  {"Coastline", "Ambient · Lisbon", {"Slow tide", "Sunrise drones", "Field recordings"}},
  {"Kilometre Zero", "Electronic · Berlin", {"Warehouse warm-up", "Minimal at noon", "Synth history"}},
  {"Town Talk", "News and talk · London", {"Morning headlines", "The long interview", "Ideas that changed cities"}},
};
const PhoneTrack PHONE_TR[NPH] = {
  {"Satellite Hearts", "Lumen Avenue", "Daylight Savings", 214},
  {"Paper Planes at Dusk", "The Ferns", "Garden Tapes", 236},
  {"Concrete Bloom", "Aria Vance", "City Flora", 198},
  {"Low Orbit", "Northbound", "Telemetry Club", 251},
  {"Kite Season", "Mehr & the Monsoon", "Terrace", 207},
};
Doc DOCS[NDOC] = {
  {"Why one-thing devices feel calmer", "One-thing devices", "Article", "Mavrik Journal", {}, {}, {}},
  {"Walden", "Walden", "Book", "Henry David Thoreau, 1854", {}, {}, {}},
  {"Meditations", "Meditations", "Book", "Marcus Aurelius, tr. George Long", {}, {}, {}},
  {"Field notes: tuning a haptic wheel", "Haptic field notes", "Article", "Mavrik Journal", {}, {}, {}},
};
static const std::vector<std::vector<const char *>> DOC_PARAS = {
  {"A phone is a doorway to everything, which means it is never only one thing. You open it to change a song and "
   "leave twenty minutes later, a little more tired. A device that can only do one job breaks that loop. There is "
   "nothing behind the music to pull you sideways.",
   "The click wheel helps too. It asks for a thumb, not your eyes. You can skip a track in a pocket, find an album "
   "in the dark, and feel each step instead of watching for it.",
   "None of this is new. Watches, radios and cameras were single-purpose for a century. What is new is how rare it "
   "feels. Owning a small object that does one thing well, and then stops, turns out to be a kind of rest."},
  {"I went to the woods because I wished to live deliberately, to front only the essential facts of life, and see "
   "if I could not learn what it had to teach, and not, when I came to die, discover that I had not lived.",
   "I did not wish to live what was not life, living is so dear; nor did I wish to practise resignation, unless it "
   "was quite necessary. I wanted to live deep and suck out all the marrow of life.",
   "Our life is frittered away by detail. Simplicity, simplicity, simplicity! I say, let your affairs be as two or "
   "three, and not a hundred or a thousand."},
  {"Begin the morning by saying to thyself, I shall meet with the busy-body, the ungrateful, arrogant, deceitful, "
   "envious, unsocial. All these things happen to them by reason of their ignorance of what is good and evil.",
   "Men seek retreats for themselves, houses in the country, sea-shores, and mountains. But it is in thy power "
   "whenever thou shalt choose to retire into thyself."},
  {"The first wheel felt dead. Every tick was the same strength, so lists felt endless and the end of them came as "
   "a surprise.",
   "Three changes fixed it. A soft double bump at the top and bottom of a list, so you know you have arrived. A "
   "firmer wall when volume hits its limit. And ticks that stay crisp when you spin fast, while the list jumps two "
   "or three rows at a time.",
   "The lesson: haptics are not decoration. They are the way the wheel talks back."},
};
const Badge BADGES[NBADGE] = {
  {"first", "First Idea", "Record your first idea", nullptr},
  {"night", "Night Owl", "Listen after midnight", nullptr},
  {"full", "Full Circle", "Close all three rings in one day", "Unlocks the Typewriter click sound"},
  {"two", "Two Weeks Strong", "Keep a 14-day streak", "Unlocks an Ember glow for the wheel"},
  {"book", "Bookworm", "Finish something in Reading", nullptr},
  {"deep", "Deep Listener", "Play an album start to finish", nullptr},
};
const Playlist PLAYLISTS[NPL] = {
  {"otg", "On-The-Go"}, {"loved", "Loved"}, {"top", "Top Rated"}, {"recent", "Recently Added"},
  {"drive", "Late Night Drive"}, {"sunday", "Sunday Morning"}, {"focus", "Deep Focus"}, {"card", "On This Card"},
};
std::vector<int> SONGS, COVER, SEED_IDEAS, CARD;
std::vector<std::string> ARTISTS, GENRES;
int RESURF = 0;

static const std::vector<Lyric> LY_TIDE = {
  {0, "• • •"}, {9, "Static on the dial and salt on the glass"},
  {16, "Every station fading as the headlights pass"}, {24, "You said the ocean keeps the songs we lose"},
  {31, "So I left the window down and let it choose"}, {39, "Low tide radio, play me something slow"},
  {46, "Hum me back to places only we would know"}, {53, "Low tide radio, don’t you let me go"},
  {61, "• • •"}, {72, "Paper cups and postcards on the dash"},
  {79, "Counting every mile marker flashing past"}, {86, "If the signal breaks before the bridge"},
  {93, "I’ll still hear you humming where the water is"}, {101, "Low tide radio, play me something slow"},
  {108, "Hum me back to places only we would know"}, {115, "Low tide radio, don’t you let me go"},
  {124, "• • •"}};
static const std::vector<Lyric> LY_DRIVE = {
  {0, "• • •"}, {22, "City in the mirror, slowly letting go"},
  {30, "Green lights all the way to the overpass glow"}, {38, "Nobody calling, nowhere I need to be"},
  {46, "Just the hum of the engine and the song on repeat"}, {55, "• • •"},
  {72, "Drive, drive, until the morning comes"}, {80, "Turn it up, turn it up till the static hums"},
  {88, "Drive, drive, till the dark is done"}, {97, "• • •"}};
static const std::vector<Lyric> LY_GOLD = {
  {0, "• • •"}, {12, "Meet me where the light goes gold"}, {19, "Before the city gets too cold"},
  {26, "Your jacket and my borrowed shoes"}, {33, "We’ve got an hour, nothing to lose"},
  {41, "Welcome to the golden hour club"}, {48, "Members only, only us"}, {55, "Every window turning amber"},
  {62, "Hold it, hold it while it lasts"}, {70, "• • •"}};

const std::vector<Lyric> *lyricsFor(const std::string &title) {
  if (title == "Low Tide Radio") return &LY_TIDE;
  if (title == "Night Drive") return &LY_DRIVE;
  if (title == "Golden Hour Club") return &LY_GOLD;
  return nullptr;
}

static const OptList OPTS[O_COUNT] = {
  {"Action Button", {"Record Idea", "Phone Mode", "Play / Pause"}},
  {"Click Sound", {"Classic", "Soft", "Typewriter"}},
  {"Haptics", {"Off", "Light", "Medium", "Strong"}},
  {"Appearance", {"Dark", "Light"}},
  {"Screen Timeout", {"30 s", "1 min", "5 min", "Never"}},
  {"Reading Speed", {"200", "250", "300", "350", "400", "500"}},
  {"EQ", {"Off", "Warm", "Bass Boost", "Vocal Clarity", "Late Night", "Treble Boost", "Acoustic", "Electronic",
          "Spoken Word"}},
  {"Volume Limit", {"Off", "85%", "70%"}},
  {"Repeat", {"Off", "All", "One"}},
  {"Sleep Timer", {"Off", "15 Minutes", "30 Minutes", "1 Hour"}},
};
const OptList &opt(OptKey k) { return OPTS[k < O_COUNT ? k : 0]; }

std::string fmt(int sec) {
  if (sec < 0) sec = 0;
  int h = sec / 3600, m = (sec % 3600) / 60, x = sec % 60;
  char b[16];
  if (h) snprintf(b, sizeof b, "%d:%02d:%02d", h, m, x);
  else snprintf(b, sizeof b, "%d:%02d", m, x);
  return b;
}

std::string sortKey(const std::string &s) {
  std::string k = s.compare(0, 4, "The ") == 0 ? s.substr(4) : s;
  for (char &c : k) if (c >= 'A' && c <= 'Z') c = char(c + 32);
  return k;
}

static size_t u8len(const std::string &s) {
  size_t n = 0;
  for (unsigned char c : s) if ((c & 0xC0) != 0x80) n++;
  return n;
}

int lineOfWord(const Doc &D, int w) {
  int L = 0;
  for (size_t i = 0; i < D.lines.size(); i++)
    if (!D.lines[i].empty() && D.lw[i] <= w) L = int(i);
  return L;
}

static int addMedia(Media m) {
  M.push_back(m);
  return int(M.size()) - 1;
}

void init() {
  M.clear();
  struct T { const char *t; int d; };
  static const std::vector<std::vector<T>> TR = {
    {{"Low Tide Radio", 221}, {"Salt & Static", 252}, {"Lighthouse Keeper", 208}, {"Paper Boats", 236},
     {"Undertow Waltz", 284}, {"Coastline (Reprise)", 151}},
    {{"Neon Orchard", 199}, {"Sugar Rush Hour", 178}, {"Velvet Static", 213}, {"Midnight Arcade", 227},
     {"Peach Season", 185}, {"Glow", 232}},
    {{"Fog Line", 312}, {"Barometer", 241}, {"Slow Weather", 380}, {"Rain on Tin", 224}, {"Clearing", 298}},
    {{"Paper Satellites", 262}, {"Orbit Decay", 238}, {"Signal / Noise", 280}, {"Low Earth", 216},
     {"Telemetry", 305}, {"Re-entry", 258}},
    {{"Glasshouse", 230}, {"Fernweh", 246}, {"Greenhouse Effect", 211}, {"Monstera", 179}, {"Condensation", 267}},
    {{"Exit 41", 271}, {"Night Drive", 302}, {"Tail Lights", 229}, {"Service Station", 192},
     {"Dashboard Glow", 255}, {"Sunrise on the Overpass", 340}},
    {{"Golden Hour Club", 224}, {"Honey & Smoke", 242}, {"Slow Dance Kitchen", 217}, {"Saffron", 201},
     {"Last Call", 270}},
    {{"Undertow", 245}, {"Breakwater", 219}, {"Driftwood Hymn", 288}, {"Sea Glass", 196}},
    {{"Small Victories", 190}, {"Training Wheels", 169}, {"Gold Star", 205}, {"Rooftop", 238}},
    {{"Fieldnotes", 213}, {"Pine Needle", 251}, {"Kettle Song", 177}, {"Woodsmoke", 264}, {"Long Way Home", 306}},
    {{"Polaroid Summer", 208}, {"Sunburn", 194}, {"Ice Cream Truck", 172}, {"Postcards", 227}},
    {{"Blue Room", 372}, {"Late Set", 341}, {"Brushwork", 295}, {"Upright", 422}, {"Last Train", 328}},
  };
  for (int ai = 0; ai < NALB; ai++) {
    ALB[ai].ids.clear();
    const auto &tr = TR[ai];
    for (size_t ti = 0; ti < tr.size(); ti++) {
      Media m;
      m.kind = SONG; m.t = tr[ti].t; m.d = tr[ti].d; m.ar = ALB[ai].ar; m.al = ALB[ai].t; m.ai = ai;
      m.n = int(ti) + 1; m.of = int(tr.size()); m.g = ALB[ai].g; m.art = art::ALB0 + ai;
      ALB[ai].ids.push_back(addMedia(m));
    }
  }
  static const std::vector<std::vector<T>> EPS = {
    {{"Shooting in Fog", 2900}, {"The Case for Film", 3130}, {"Night Skies Without a Tripod", 2465}},
    {{"Why Boredom Is Good for You", 1980}, {"The Hundred-Year Product", 2410}, {"The Art of Saying No", 1745}},
    {{"The Last Watchmaker on the Street", 2620}, {"Clay, Fire, Patience", 2280}, {"A Chair Built to Outlive You", 2735}},
  };
  for (int pi = 0; pi < NPOD; pi++) {
    PODS[pi].ids.clear();
    for (size_t ti = 0; ti < EPS[pi].size(); ti++) {
      Media m;
      m.kind = POD; m.t = EPS[pi][ti].t; m.d = EPS[pi][ti].d; m.ar = PODS[pi].t; m.al = PODS[pi].host; m.pi = pi;
      m.n = int(ti) + 1; m.of = int(EPS[pi].size()); m.art = art::POD0 + pi;
      PODS[pi].ids.push_back(addMedia(m));
    }
  }
  static const std::vector<std::vector<T>> CH = {
    {{"The Keeper", 1840}, {"Fog Signals", 2105}, {"The Ledger", 1960}, {"Winter Light", 2230}},
    {{"Unplugged", 1520}, {"The Long Walk", 1790}, {"Listening", 1655}},
  };
  for (int bi = 0; bi < NBOOK; bi++) {
    BOOKS[bi].ids.clear();
    for (size_t ti = 0; ti < CH[bi].size(); ti++) {
      Media m;
      m.kind = BOOK; m.t = "Ch. " + std::to_string(ti + 1) + " · " + CH[bi][ti].t; m.d = CH[bi][ti].d;
      m.ar = BOOKS[bi].by; m.al = BOOKS[bi].t; m.bi = bi; m.n = int(ti) + 1; m.of = int(CH[bi].size());
      m.art = art::BOOK0 + bi;
      BOOKS[bi].ids.push_back(addMedia(m));
    }
  }
  struct SI { const char *t; int d; const char *when; int num; };
  static const SI seeds[3] = {{"Stronger haptic tick on A–Z jumps", 18, "9:12 AM", 1},
                              {"Podcast idea: interview local repair shops", 42, "6 days ago", 2},
                              {"", 11, "10:03 AM", 3}};
  SEED_IDEAS.clear();
  for (int i = 2; i >= 0; i--) {
    Media m;
    m.kind = IDEA; m.t = seeds[i].t; m.d = seeds[i].d; m.ar = "Voice note"; m.al = seeds[i].when;
    m.num = seeds[i].num; m.art = art::IDEA;
    int id = addMedia(m);
    SEED_IDEAS.push_back(id);
    if (seeds[i].num == 2) RESURF = id;
  }

  SONGS.clear();
  for (size_t i = 0; i < M.size(); i++) if (M[i].kind == SONG) SONGS.push_back(int(i));
  std::stable_sort(SONGS.begin(), SONGS.end(), [](int a, int b) { return sortKey(M[a].t) < sortKey(M[b].t); });
  ARTISTS.clear(); GENRES.clear();
  for (int i = 0; i < NALB; i++) {
    if (std::find(ARTISTS.begin(), ARTISTS.end(), ALB[i].ar) == ARTISTS.end()) ARTISTS.push_back(ALB[i].ar);
    if (std::find(GENRES.begin(), GENRES.end(), ALB[i].g) == GENRES.end()) GENRES.push_back(ALB[i].g);
  }
  std::sort(ARTISTS.begin(), ARTISTS.end(), [](const std::string &a, const std::string &b) { return sortKey(a) < sortKey(b); });
  std::sort(GENRES.begin(), GENRES.end());
  COVER.clear();
  for (int i = 0; i < NALB; i++) COVER.push_back(i);
  std::stable_sort(COVER.begin(), COVER.end(), [](int a, int b) {
    std::string x = sortKey(ALB[a].ar), y = sortKey(ALB[b].ar);
    return x != y ? x < y : ALB[a].yr < ALB[b].yr;
  });

  for (int di = 0; di < NDOC; di++) {
    Doc &D = DOCS[di];
    D.lines.clear(); D.lw.clear(); D.words.clear();
    const auto &paras = DOC_PARAS[di];
    for (size_t pi = 0; pi < paras.size(); pi++) {
      std::string p = paras[pi], cur;
      int w0 = int(D.words.size());
      size_t i = 0;
      while (i < p.size()) {
        while (i < p.size() && p[i] == ' ') i++;
        size_t j = i;
        while (j < p.size() && p[j] != ' ') j++;
        if (j == i) break;
        std::string w = p.substr(i, j - i);
        i = j;
        if (!cur.empty() && u8len(cur + " " + w) > 40) {
          D.lines.push_back(cur); D.lw.push_back(w0); w0 = int(D.words.size()); cur = w;
        } else cur = cur.empty() ? w : cur + " " + w;
        D.words.push_back(w);
      }
      if (!cur.empty()) { D.lines.push_back(cur); D.lw.push_back(w0); }
      if (pi + 1 < paras.size()) { D.lines.push_back(""); D.lw.push_back(int(D.words.size())); }
    }
  }
  CARD.clear();
}

int addCardTrack(const std::string &path) {
  Media m;
  size_t slash = path.find_last_of('/');
  std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
  size_t dot = name.find_last_of('.');
  if (dot != std::string::npos) name = name.substr(0, dot);
  for (char &c : name) if (c == '_') c = ' ';
  std::string folder = "microSD";
  if (slash != std::string::npos && slash > 0) {
    size_t s2 = path.find_last_of('/', slash - 1);
    std::string f = path.substr(s2 == std::string::npos ? 0 : s2 + 1, slash - (s2 == std::string::npos ? 0 : s2 + 1));
    if (!f.empty() && f != "music") folder = f;
  }
  // A card file whose name matches a library song plays for that song.
  for (int id : SONGS) {
    if (M[id].path.empty() && sortKey(M[id].t) == sortKey(name)) {
      M[id].path = path;
      CARD.push_back(id);
      return id;
    }
  }
  unsigned h = 0;
  for (char c : name) h = h * 31 + (unsigned char)c;
  m.kind = SONG; m.t = name; m.d = 0; m.ar = "On this card"; m.al = folder; m.g = "";
  m.art = art::ALB0 + int(h % NALB); m.path = path;
  int id = addMedia(m);
  CARD.push_back(id);
  SONGS.push_back(id);
  std::stable_sort(SONGS.begin(), SONGS.end(), [](int a, int b) { return sortKey(M[a].t) < sortKey(M[b].t); });
  return id;
}

}  // namespace data
