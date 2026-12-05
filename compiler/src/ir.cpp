#include "minic/ir.hpp"
#include <cstdlib>
#include <cmath>
#include <sstream>
#include <optional>
namespace minic {
namespace {
std::optional<std::string> constant(const NodePtr& n){
 if(auto l=std::dynamic_pointer_cast<Literal>(n))return l->value;
 auto b=std::dynamic_pointer_cast<Binary>(n);if(!b)return {};
 auto l=constant(b->left),r=constant(b->right);if(!l||!r)return {};
 if(b->op=="unary!"&&(*r=="true"||*r=="false"))return *r=="true"?"false":"true";
 if((b->op=="&&"||b->op=="||")&&(*l=="true"||*l=="false")&&(*r=="true"||*r=="false")){
  bool left=*l=="true",right=*r=="true";
  return (b->op=="&&"?(left&&right):(left||right))?"true":"false";
 }
 if((b->op=="=="||b->op=="!=")&&(*l=="true"||*l=="false")&&(*r=="true"||*r=="false")){
  bool equal=*l==*r;
  return (b->op=="=="?equal:!equal)?"true":"false";
 }
 char*le=nullptr;char*re=nullptr;double a=std::strtod(l->c_str(),&le),v=std::strtod(r->c_str(),&re);
 if(!le||*le||!re||*re||(b->op=="/"&&v==0))return {};
 if(b->op=="==")return a==v?"true":"false";if(b->op=="!=")return a!=v?"true":"false";if(b->op=="<")return a<v?"true":"false";if(b->op=="<=")return a<=v?"true":"false";if(b->op==">")return a>v?"true":"false";if(b->op==">=")return a>=v?"true":"false";
 double z=b->op=="+"?a+v:b->op=="-"?a-v:b->op=="*"?a*v:b->op=="/"?a/v:std::nan("");if(std::isnan(z))return {};
 std::ostringstream s;s<<z;return s.str();
}
struct Generator {
 int temp=0,label=0; std::vector<std::string> code;
 std::string expr(const NodePtr& n){
  if(auto x=std::dynamic_pointer_cast<Literal>(n))return x->value;
  if(auto x=std::dynamic_pointer_cast<Identifier>(n))return x->name;
  if(auto x=std::dynamic_pointer_cast<Call>(n)){std::string args;for(auto&a:x->args){auto v=expr(a);code.push_back("param "+v);}auto t="t"+std::to_string(++temp);code.push_back(t+" = call "+x->name+", "+std::to_string(x->args.size()));return t;}
  if(auto x=std::dynamic_pointer_cast<Binary>(n)){
   if(auto folded=constant(n))return *folded;
   auto t="t"+std::to_string(++temp);
   if(x->op=="unary!"){auto value=expr(x->right);code.push_back(t+" = ! "+value);return t;}
   if(x->op=="&&"){
    auto left=expr(x->left),rightLabel="L"+std::to_string(++label),endLabel="L"+std::to_string(++label);
    code.push_back("if "+left+" goto "+rightLabel);code.push_back(t+" = false");code.push_back("goto "+endLabel);code.push_back(rightLabel+":");
    auto right=expr(x->right);code.push_back(t+" = "+right);code.push_back(endLabel+":");return t;
   }
   if(x->op=="||"){
    auto left=expr(x->left),trueLabel="L"+std::to_string(++label),endLabel="L"+std::to_string(++label);
    code.push_back("if "+left+" goto "+trueLabel);auto right=expr(x->right);code.push_back(t+" = "+right);code.push_back("goto "+endLabel);code.push_back(trueLabel+":");code.push_back(t+" = true");code.push_back(endLabel+":");return t;
   }
   auto l=expr(x->left),r=expr(x->right);code.push_back(t+" = "+l+" "+(x->op=="unary-"?"-":x->op)+" "+r);return t;
  }
  return "?";
 }
 void stmt(const NodePtr& n){
  if(auto x=std::dynamic_pointer_cast<VarDecl>(n)){if(x->init)code.push_back(x->name+" = "+expr(x->init));}
  else if(auto x=std::dynamic_pointer_cast<Assign>(n))code.push_back(x->name+" = "+expr(x->value));
  else if(auto x=std::dynamic_pointer_cast<Return>(n))code.push_back(x->value?"return "+expr(x->value):"return");
  else if(auto x=std::dynamic_pointer_cast<ExprStmt>(n))expr(x->value);
  else if(auto x=std::dynamic_pointer_cast<Block>(n))for(auto&i:x->items)stmt(i);
  else if(auto x=std::dynamic_pointer_cast<If>(n)){auto cond=expr(x->condition);auto yes="L"+std::to_string(++label),end="L"+std::to_string(++label);code.push_back("if "+cond+" goto "+yes);if(x->elseBranch)stmt(x->elseBranch);code.push_back("goto "+end);code.push_back(yes+":");stmt(x->thenBranch);code.push_back(end+":");}
  else if(auto x=std::dynamic_pointer_cast<While>(n)){auto head="L"+std::to_string(++label),body="L"+std::to_string(++label),end="L"+std::to_string(++label);code.push_back(head+":");code.push_back("if "+expr(x->condition)+" goto "+body);code.push_back("goto "+end);code.push_back(body+":");stmt(x->body);code.push_back("goto "+head);code.push_back(end+":");}
 }
};
}
std::vector<std::string> generate_ir(const Program& p){Generator g;for(auto&i:p.items){if(auto f=std::dynamic_pointer_cast<Function>(i)){if(!f->body)continue;g.code.push_back(f->name+":");for(auto&c:f->body->items)g.stmt(c);}else g.stmt(i);}return g.code;}
}
