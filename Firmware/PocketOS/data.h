#pragma once
// The Pocket OS 1.3 library and content, ported from the browser prototype.
#include <stdint.h>
#include <string>
#include <vector>

namespace data {

enum Kind : uint8_t { SONG, POD, BOOK, IDEA };

struct Media {
  uint8_t kind = SONG;
  std::string t;       // title
  int d = 0;           // duration in seconds (0 = not known yet)
  std::string ar, al;  // artist / album (or host, show, "Voice note", time)
  int ai = -1, pi = -1, bi = -1;
  int n = 1, of = 1;
  std::string g;       // genre
  int art = 0;         // art::Id
  int num = 0;         // idea number
  std::string quote;   // reading line an idea was recorded on
  std::string path;    // real audio file on the card, if any
};

struct Album { const char *t, *ar; int yr; const char *g; std::vector<int> ids; };
struct Show { const char *t, *host; std::vector<int> ids; };
struct Book { const char *t, *by; std::vector<int> ids; };
struct Station { const char *n, *g; const char *s[3]; };
struct PhoneTrack { const char *t, *ar, *al; int d; };
struct Doc {
  const char *t, *shortName, *kind, *by;
  std::vector<std::string> lines;
  std::vector<int> lw;
  std::vector<std::string> words;
};
struct Lyric { int t; const char *s; };
struct Badge { const char *k, *t, *d, *reward; };
struct Playlist { const char *k, *t; };
struct OptList { const char *title; std::vector<const char *> vals; };

constexpr int NALB = 12, NPOD = 3, NBOOK = 2, NST = 8, NPH = 5, NDOC = 4, NBADGE = 6, NPL = 8;

extern std::vector<Media> M;
extern Album ALB[NALB];
extern Show PODS[NPOD];
extern Book BOOKS[NBOOK];
extern const Station STATIONS[NST];
extern const PhoneTrack PHONE_TR[NPH];
extern Doc DOCS[NDOC];
extern const Badge BADGES[NBADGE];
extern const Playlist PLAYLISTS[NPL];
extern std::vector<int> SONGS;        // all songs, sorted by title (ignoring "The ")
extern std::vector<std::string> ARTISTS, GENRES;
extern std::vector<int> COVER;        // album indices in Cover Flow order
extern std::vector<int> SEED_IDEAS;   // newest first
extern std::vector<int> CARD;         // songs found on the microSD card
extern int RESURF;                    // the idea Today resurfaces

const std::vector<Lyric> *lyricsFor(const std::string &title);
int lineOfWord(const Doc &D, int w);

// Option lists: Action Button, Click Sound, Haptics, Appearance, Screen
// Timeout, Reading Speed, EQ, Volume Limit, Repeat, Sleep Timer.
enum OptKey : uint8_t { O_ACT, O_CLICK, O_HAPT, O_THEME, O_TMO, O_WPM, O_EQ, O_VLIM, O_REP, O_SLEEP, O_COUNT };
const OptList &opt(OptKey k);

void init();
// Adds a real file from the card; returns its media id.
int addCardTrack(const std::string &path);
std::string fmt(int sec);
std::string sortKey(const std::string &s);

}  // namespace data
