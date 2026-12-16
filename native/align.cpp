#include "primitives.h"
#include <memory>
// Arguments: role mode directory comma-separated-public-sizes port threads cap
int main(int argc,char** argv){
 try{
  if(argc!=8)throw std::runtime_error("role mode directory sizes port threads cap required");
  int role=std::stoi(argv[1]);std::string mode=argv[2],dir=argv[3];
  std::vector<u64> ns;std::stringstream ss(argv[4]);for(std::string v;std::getline(ss,v,',');)ns.push_back(std::stoull(v));
  int m=ns.size(),port=std::stoi(argv[5]);u64 threads=std::stoull(argv[6]),cap=std::stoull(argv[7]);
  if(m<3||m>32||role<1||role>m||!threads||!cap||(mode!="intersection"&&mode!="difference"))throw std::runtime_error("invalid parameters");
  auto own=load(dir+"/P"+std::to_string(role)+".txt");if(own.size()!=ns[role-1])throw std::runtime_error("size mismatch");
  PRNG prng(oc::sysRandomSeed());Stats stats{mode,role};auto total=Clock::now();
  std::vector<std::unique_ptr<Socket>> channels(m+1);int edge=0;
  for(int a=1;a<=m;++a)for(int b=a+1;b<=m;++b,++edge)if(role==a||role==b)channels[role==a?b:a]=std::make_unique<Socket>(connect(port+edge,role==a));
  auto ch=[&](int peer)->Socket&{return *channels.at(peer);};
  stats.phase("connect",total);auto core=Clock::now(),t=Clock::now();
  block hashseed,columnSalt;
  if(role==1){hashseed=prng.get();columnSalt=prng.get();for(int i=2;i<m;++i){tx(ch(i),hashseed);tx(ch(i),columnSalt);}}
  else if(role<m){rx(ch(1),hashseed);rx(ch(1),columnSalt);}
  // Final party does not take part in correlated OKVS.
  Blocks labels;u64 okvsBytes=0;
  if(role<m){
   u64 maxn=*std::max_element(ns.begin(),ns.end()-1);Okvs okvs(maxn,threads,hashseed,columnSalt);Blocks d(okvs.size());okvsBytes=d.size()*16;
   if(role==1){
    labels.resize(ns[0]);for(auto& x:labels)x=prng.get();d=okvs.encode(own,labels,prng);
    for(int i=3;i<m;++i){block seed=prng.get();PRNG g(seed);Blocks share(d.size());g.get(share.data(),share.size());for(u64 j=0;j<d.size();++j)d[j]=d[j]^share[j];tx(ch(i),seed);}
    sendblocks(ch(2),d);stats.phase("offline_local",t);
   }else if(role==2){
    recvblocks(ch(1),d);stats.phase("offline_local",t);auto refreshStart=Clock::now();d=okvs.refresh(own,d,prng);
    for(int i=3;i<m;++i){Blocks fresh(d.size());recvblocks(ch(i),fresh);for(u64 j=0;j<d.size();++j)d[j]=d[j]^fresh[j];}
    labels=okvs.decode(own,d);stats.phase("refresh_aggregate_local",refreshStart);std::set<std::string> seen;for(auto x:labels)if(!seen.insert(hex(x)).second)throw std::runtime_error("duplicate pivot label; abort");
   }else{block seed;rx(ch(1),seed);PRNG g(seed);g.get(d.data(),d.size());stats.phase("offline_local",t);auto refreshStart=Clock::now();auto fresh=okvs.refresh(own,d,prng);sendblocks(ch(2),fresh);stats.phase("refresh_aggregate_local",refreshStart);}
  }
  stats.phase("correlated_okvs",t);t=Clock::now();u64 n=ns[0];Blocks residual(n,oc::ZeroBlock),last(n,oc::ZeroBlock);
  if(role==1||role==2)residual=bopprf(role==2,ch(role==1?2:1),labels,n,ns[1],prng,threads,cap,"fourth-label-membership",stats);
  stats.phase("label_bopprf",t);t=Clock::now();
  if(role==1||role==m){
   Socket& s=ch(role==1?m:1);
   if(mode=="intersection")last=bopprf(role==m,s,own,n,ns[m-1],prng,threads,cap,"fourth-last-membership",stats);
   else{
    auto bits=bsspmt(role==m,s,own,n,ns[m-1],prng,threads,cap,stats,nullptr);
    stats.phase("last_bssPMT",t);t=Clock::now();
    if(n){
     if(role==m){oc::IknpOtExtSender ot;std::vector<std::array<block,2>> pair(n);macoro::sync_wait(ot.genBaseOts(prng,s));macoro::sync_wait(ot.send(pair,prng,s));for(u64 k=0;k<n;++k)last[k]=pair[k][bits[k]];}
     else{oc::IknpOtExtReceiver ot;macoro::sync_wait(ot.genBaseOts(prng,s));macoro::sync_wait(ot.receive(bits,last,prng,s));}
    }
   }
  }
  stats.phase(mode=="intersection"?"last_bopprf":"last_ROT",t);t=Clock::now();
  // Secure reconstruction refinement: P1 never receives the two sender masks.
  // Pm's residual moves to P2. P1/P2 jointly compute isZero(A_res+B_res)
  // using GMW and reveal only the final result bits to P1.
  if(role==m)sendblocks(ch(2),last);
  if(role==2)recvblocks(ch(m),last);
  u64 outputs=0;
  if(role==1||role==2){
   for(u64 k=0;k<n;++k)residual[k]=residual[k]^last[k];
   oc::BitVector result(n);
   if(n){auto circuit=isZeroCircuit(128);Gmw g;g.init(n,circuit,threads,role-1,prng.get());g.setInput<block>(0,oc::MatrixView<block>(residual.data(),n,1));macoro::sync_wait(g.run(ch(role==1?2:1)));auto bytes=g.getOutputView(0);std::copy(bytes.begin(),bytes.begin()+result.sizeBytes(),result.data());
    if(role==2){tx(ch(1),result);macoro::sync_wait(ch(1).flush());}
    else{oc::BitVector other(n);rx(ch(2),other);result^=other;}
   }
   if(role==1){std::ofstream f(dir+"/output.txt");for(u64 k=0;k<n;++k)if(result[k]){f<<hex(own[k])<<'\n';++outputs;}}
  }
  stats.phase("secure_reconstruction",t);
  int done=1;if(role==1){for(int i=2;i<=m;++i)rx(ch(i),done);for(int i=2;i<=m;++i)tx(ch(i),done);}else{tx(ch(1),done);rx(ch(1),done);}
  u64 sent=0,received=0;for(auto& s:channels)if(s){macoro::sync_wait(s->flush());sent+=s->bytesSent();received+=s->bytesReceived();}
  struct rusage usage;getrusage(RUSAGE_SELF,&usage);
  std::ofstream f(dir+"/P"+std::to_string(role)+".json");f<<std::setprecision(12)<<"{\"role\":"<<role<<",\"mode\":\""<<mode<<"\",\"core_seconds\":"<<std::chrono::duration<double>(Clock::now()-core).count()<<",\"total_seconds\":"<<std::chrono::duration<double>(Clock::now()-total).count()<<",\"sent_bytes\":"<<sent<<",\"received_bytes\":"<<received<<",\"peak_rss_kib\":"<<usage.ru_maxrss<<",\"program_entries\":"<<stats.entries<<",\"opprf_calls\":"<<stats.calls<<",\"okvs_vector_bytes\":"<<okvsBytes<<",\"phases\":{";
  for(u64 j=0;j<stats.phases.size();++j){if(j)f<<',';f<<'\"'<<stats.phases[j].first<<"\":"<<stats.phases[j].second;}f<<"}";if(role==1)f<<",\"output_count\":"<<outputs;f<<"}\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
