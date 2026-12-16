// Layout/estado/importador Series360 com fixtures genericas.
#include <cstdio>
#include <map>
#include <set>
#include "config/config.h"
#include "data/catalog.h"
#include "paths/state.h"
using namespace metrone;
static int failures=0;
#define CHECK(c) do{ if(!(c)){ std::printf("FALHOU %s:%d %s\n",\
  __FILE__,__LINE__,#c); failures++; } }while(0)
struct FakeFiles : IStateFiles {
  std::map<std::string,std::string> data;
  std::set<std::string> dirs;
  bool readText(const std::string& p,std::string& o) override {
    auto it=data.find(p); if(it==data.end()) return false;
    o=it->second; return true; }
  bool writeText(const std::string& p,const std::string& t) override {
    data[p]=t; return true; }
  bool exists(const std::string& p) override {
    return data.count(p)>0; }
  bool ensureDir(const std::string& p) override {
    dirs.insert(p); return true; }
};
int main(){
  Paths p;
  CHECK(p.config()=="game:\\config.ini");
  CHECK(p.coverFor(0x4D5307E6)=="game:\\capas\\4D5307E6.bin");
  CHECK(p.backgroundFor(0x123)=="game:\\fundos\\00000123.bin");
  // Parse/serialize tolerante de cada .txt
  auto cols=parseCollections(
    "#0 Favoritos\nHdd1:\\Games\\Exemplo\\default.xex\nlixo\n"
    "#999 Ocultos\nUsb0:\\Content\\0000000000000000\\4D5307E6\\x\n");
  CHECK(cols.size()==2&&cols[0].members.size()==2);
  CHECK(parseCollections(serializeCollections(cols)).size()==2);
  auto rec=parseRecents("K 4D5307E6 100\nquebrado\nK 12345678 200\n");
  CHECK(rec.size()==2&&rec[1].timestamp==200);
  CHECK(parseRecents(serializeRecents(rec)).size()==2);
  auto tempo=parsePlayTime("4D5307E6 60\n4D5307E6 30\n");
  CHECK(tempo[0x4D5307E6]==90);
  auto pastas=parseScanFolders("Hdd1:\\Games|7|0\nUsb:\\Games\n");
  CHECK(pastas.size()==2&&pastas[0].type==7);
  auto nomes=parseNames("4D5307E6|Nome Editado\nsem-barra\n");
  CHECK(nomes[0x4D5307E6]=="Nome Editado");
  // Estado aplicado ao catalogo + fileira por colecao numerica
  GameList games(2);
  games[0].titleId=0x4D5307E6; games[0].name="Original";
  games[0].path="Hdd1:\\Games\\Exemplo";
  games[1].titleId=0x12345678; games[1].name="Outro";
  UserState st; st.collections=cols; st.recents=rec;
  st.playSeconds=tempo; st.names=nomes;
  applyState(games,st);
  CHECK(games[0].favorite&&games[0].name=="Nome Editado");
  CHECK(games[0].playSeconds==90&&games[0].lastPlayedRank==2);
  CHECK(games[1].lastPlayedRank==1);
  RowConfig row; row.source=RowSource::Collection; row.key="999";  // ocultos: membro por TitleID no caminho
  CHECK(selectRow(games,row).size()==1);
  // Store preguicoso: load nao cria; save cria so o pedido
  FakeFiles fake; StateStore store(fake,Paths("game:\\"));
  CHECK(store.load().collections.empty()&&fake.data.empty());
  CHECK(store.saveCollections(st));
  CHECK(fake.data.size()==1&&fake.data.count("game:\\colecoes.txt"));
  CHECK(store.ensureCacheDirs());
  CHECK(fake.dirs.count("game:\\capas")&&
        fake.dirs.count("game:\\cache"));
  // Importador: mescla, nao escreve na origem, nao reimporta
  FakeFiles io;
  io.data["Hdd1:\\apps\\Series360\\colecoes.txt"]=
    "#1000 Generica\nHdd1:\\Games\\Exemplo\\default.xex\n";
  io.data["Hdd1:\\apps\\Series360\\recentes.txt"]="K 4D5307E6 300\n";
  io.data["Hdd1:\\apps\\Series360\\tempo.txt"]="4D5307E6 120\n";
  io.data["Hdd1:\\apps\\Series360\\pastas.txt"]="Hdd1:\\Games|7|0\n";
  io.data["Hdd1:\\apps\\Series360\\nomes.txt"]="12345678|Importado\n";
  io.data["Hdd1:\\apps\\Series360\\config.ini"]=
    "faixa=0\nfundoanimado=0\nresolucao720=1\ntextocompacto=1\n"
    "cor=2\nfonte=1\nftpsenha=segredo\nlinkchave=segredo\n";
  size_t sourceFiles=io.data.size();
  UserState mine; mine.names[0x12345678]="Meu nome";
  Config cfg;
  CHECK(importSeries360(io,Paths("game:\\"),
        "Hdd1:\\apps\\Series360",mine,cfg));
  CHECK(mine.collections.size()==1&&mine.recents.size()==1);
  CHECK(mine.playSeconds[0x4D5307E6]==120);
  CHECK(mine.names[0x12345678]=="Meu nome");  // nao sobrescreve
  CHECK(!cfg.showBanner&&cfg.force720p&&cfg.compactText);
  CHECK(cfg.accentIndex==2&&cfg.fontFamily=="alternativa");
  CHECK(serializeConfig(cfg).find("segredo")==std::string::npos);
  // Origem intacta: unico arquivo novo e o marcador nosso
  CHECK(io.data.size()==sourceFiles+1);
  CHECK(io.data.count("game:\\importado_series360.txt"));
  CHECK(!importSeries360(io,Paths("game:\\"),
        "Hdd1:\\apps\\Series360",mine,cfg));
  CHECK(!importSeries360(io,Paths("game:\\"),"",mine,cfg));
  // Config do importador ida e volta
  Config c2=parseConfig("importar_series360=Hdd1:\\apps\\Series360\n");
  CHECK(c2.importSeries360=="Hdd1:\\apps\\Series360");
  CHECK(parseConfig(serializeConfig(c2)).importSeries360==
        c2.importSeries360);
  // OTA: so executavel/marcador/assets; estado e cache intocaveis
  CHECK(otaMayReplacePath("default.xex"));
  CHECK(otaMayReplacePath("assets\\fontes\\fontes.bin"));
  CHECK(!otaMayReplacePath("config.ini"));
  CHECK(!otaMayReplacePath("colecoes.txt"));
  CHECK(!otaMayReplacePath("recentes.txt"));
  CHECK(!otaMayReplacePath("capas\\4D5307E6.bin"));
  CHECK(!otaMayReplacePath("fundos\\4D5307E6.bin"));
  CHECK(!otaMayReplacePath("cache\\pastas_assinatura.txt"));
  if(failures){ std::printf("%d teste(s) falharam\n",failures);
    return 1; }
  std::printf("testes de layout/estado passaram\n");
  return 0;
}
