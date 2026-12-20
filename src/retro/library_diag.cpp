#include "retro/library_scan.h"
// Diagnostico da biblioteca na tela (2026-12-19): o detalhe por
// sistema so ia p/ o metrone.log e pegar log exige pendrive.
// Configuracoes > Atualizar biblioteca mostra estas linhas; o
// dono manda foto da TV. Texto sem acento, padrao da tela.
namespace metrone {
std::string metroneBuildStamp(){
  return std::string(__DATE__)+" "+__TIME__;
}
std::string buildRetroScanDiagnostic(
    const std::string& headline,int scannedGames,
    int scannedSystems,const std::vector<RetroScanDiag>& diags,
    int emuCount){
  std::string out=headline;
  out+="\nvarredura: "+std::to_string(scannedGames)+
       " jogos em "+std::to_string(scannedSystems)+
       " sistemas | build "+metroneBuildStamp();
  if(emuCount==0)
    out+="\nsalvia.cfg nao lido ou sem abas: confira "
         "retro_cores_pasta no config.ini";
  // Sistemas com jogo, compacto, confirma o que entrou.
  std::string ok;
  for(const RetroScanDiag& d:diags)
    if(d.accepted>0){
      if(!ok.empty()) ok+=", ";
      ok+=d.id+" "+std::to_string(d.accepted);
    }
  if(!ok.empty()) out+="\nentraram: "+ok;
  // Arte do scraper + trapaças por sistema (2026-12-19: "nao tem
  // o scraper e nem os cht"): pasta tentada e o que achou, na TV.
  int artShown=0;
  for(const RetroScanDiag& d:diags){
    if(d.accepted==0||artShown>=4) continue;
    artShown++;
    out+="\n"+d.id+" arte: "+
        (d.assetsDir.empty()?"(sem assets)":d.assetsDir)+
        " images.bin="+(d.packedArt?"sim":"nao")+
        " cht="+std::to_string(d.cheatGames)+"/"+
        std::to_string(d.accepted);
  }
  // Falhas so das abas da config: sistema da tabela sem pasta
  // e normal (reserva), nao e erro p/ mostrar.
  int shown=0,hidden=0;
  for(const RetroScanDiag& d:diags){
    if(!d.fromConfig||d.accepted>0) continue;
    if(shown>=4){ hidden++; continue; }
    shown++;
    std::string why;
    if(d.seen==0&&d.listFail>0) why="nao listou a pasta";
    else if(d.seen==0) why="pasta vazia (0 vistos)";
    else why=std::to_string(d.seen)+" vistos, 0 aceitos";
    out+="\n"+d.id+": 0 jogos - "+why+" - "+d.mainDir;
  }
  if(hidden>0)
    out+="\n+"+std::to_string(hidden)+
         " sistemas sem jogos (detalhe no metrone.log)";
  return out;
}
} // namespace metrone
