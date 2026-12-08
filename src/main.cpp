#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <map>
#include <set>
struct Part { char type; std::string a,b; double value; };
int main(){try{
 std::vector<Part> parts; std::map<std::string,int> nodes; std::set<std::string> names; std::string line; int nv=0;
 while(std::getline(std::cin,line)){
  if(line.empty() || line[0]=='*') continue;
  std::istringstream s(line); std::string name,a,b,extra; double v;
  if(!(s>>name>>a>>b>>v)||s>>extra||!std::isfinite(v)||!names.insert(name).second) throw std::runtime_error("invalid or duplicate element");
  char t=name[0]; if(t!='R'&&t!='V'&&t!='I') throw std::runtime_error("only R,V,I supported");
  if(t=='R'&&(v<=0||!std::isfinite(1/v))) throw std::runtime_error("invalid resistance");
  for(auto n:{a,b}) if(n!="0"&&!nodes.contains(n)){int k=nodes.size();nodes[n]=k;}
  parts.push_back({t,a,b,v}); if(t=='V')nv++;
 }
 int nn=nodes.size(), n=nn+nv; if(n==0||n>500)throw std::runtime_error("invalid circuit size");
 std::vector<std::vector<double>> m(n,std::vector<double>(n+1));
 auto idx=[&](const std::string& s){return s=="0"?-1:nodes.at(s);};
 auto add=[&](int i,int j,double v){if(i>=0&&j>=0)m[i][j]+=v;}; int k=nn;
 for(auto p:parts){int a=idx(p.a),b=idx(p.b); if(p.type=='R'){double g=1/p.value;add(a,a,g);add(b,b,g);add(a,b,-g);add(b,a,-g);}else if(p.type=='I'){add(a,n,-p.value);add(b,n,p.value);}else{add(a,k,1);add(b,k,-1);add(k,a,1);add(k,b,-1);add(k,n,p.value);k++;}}
 for(auto& row:m){double scale=0;for(int j=0;j<n;j++)scale=std::max(scale,std::abs(row[j]));if(scale==0||!std::isfinite(scale))throw std::runtime_error("singular circuit");for(double& x:row)x/=scale;}
 for(int i=0;i<n;i++){int p=i;for(int j=i+1;j<n;j++)if(std::abs(m[j][i])>std::abs(m[p][i]))p=j; if(std::abs(m[p][i])<1e-13)throw std::runtime_error("singular or ill-conditioned circuit");std::swap(m[i],m[p]);for(int j=i+1;j<n;j++){double f=m[j][i]/m[i][i];for(int l=i;l<=n;l++)m[j][l]-=f*m[i][l];}}
 std::vector<double>x(n);for(int i=n-1;i>=0;i--){double v=m[i][n];for(int j=i+1;j<n;j++)v-=m[i][j]*x[j];x[i]=v/m[i][i];if(!std::isfinite(x[i]))throw std::runtime_error("non-finite solution");}
 std::cout<<std::setprecision(15);for(auto [name,i]:nodes)std::cout<<name<<" "<<x[i]<<"\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
