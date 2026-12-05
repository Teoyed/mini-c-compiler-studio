#include "minic/semantic.hpp"
#include <unordered_set>
#include <unordered_map>
namespace minic {
namespace {
void collectSymbols(const NodePtr& n,const std::string& scope,std::vector<Symbol>& out,int& nextBlock,int& nextOffset){
 if(auto v=std::dynamic_pointer_cast<VarDecl>(n))out.push_back({v->name,v->type,"variable",scope,nextOffset++,{}});
 else if(auto f=std::dynamic_pointer_cast<Function>(n)){std::vector<std::string> ps;for(auto&p:f->params)ps.push_back(p.first);out.push_back({f->name,f->type,"function","global",-1,ps});if(!f->body)return;std::string inner=f->name;for(auto&p:f->params)out.push_back({p.second,p.first,"parameter",inner,nextOffset++,{}});for(auto&c:f->body->items)collectSymbols(c,inner,out,nextBlock,nextOffset);}
 else if(auto b=std::dynamic_pointer_cast<Block>(n)){std::string child=scope+"/block"+std::to_string(nextBlock++);for(auto&c:b->items)collectSymbols(c,child,out,nextBlock,nextOffset);}
 else if(auto i=std::dynamic_pointer_cast<If>(n)){collectSymbols(i->thenBranch,scope,out,nextBlock,nextOffset);if(i->elseBranch)collectSymbols(i->elseBranch,scope,out,nextBlock,nextOffset);}
 else if(auto w=std::dynamic_pointer_cast<While>(n))collectSymbols(w->body,scope,out,nextBlock,nextOffset);
}
}
std::vector<Symbol> build_symbols(const Program& p){std::vector<Symbol> collected;int nextBlock=0,nextOffset=0;for(auto&item:p.items)collectSymbols(item,"global",collected,nextBlock,nextOffset);std::vector<Symbol> out;std::unordered_map<std::string,size_t> functions;for(auto&symbol:collected){if(symbol.kind=="function"){auto found=functions.find(symbol.name);if(found==functions.end()){functions[symbol.name]=out.size();out.push_back(std::move(symbol));}else out[found->second].parameters=std::move(symbol.parameters);}else out.push_back(std::move(symbol));}return out;}
namespace {
using Scope=std::vector<std::unordered_set<std::string>>;
using Types=std::vector<std::unordered_map<std::string,std::string>>;
struct Signature{std::string result;std::vector<std::string> params;};
using Functions=std::unordered_map<std::string,Signature>;
bool sameSignature(const Signature& left,const Signature& right){return left.result==right.result&&left.params==right.params;}
bool numeric(const std::string& type){return type=="int"||type=="float";}
bool compatible(const std::string& expected,const std::string& actual){return expected==actual||(expected=="float"&&actual=="int");}
std::string commonNumeric(const std::string& left,const std::string& right){if(!numeric(left)||!numeric(right))return {};return left=="float"||right=="float"?"float":"int";}
std::string located(const Node* n,const std::string& message){return n&&n->line>0?"at "+std::to_string(n->line)+":"+std::to_string(n->column)+": "+message:message;}
bool exists(const Scope& s,const std::string& n){for(auto i=s.rbegin();i!=s.rend();++i)if(i->count(n))return true;return false;}
std::string lookup(const Types& t,const std::string& n){for(auto i=t.rbegin();i!=t.rend();++i){auto f=i->find(n);if(f!=i->end())return f->second;}return {};}
std::string expr(const NodePtr& n,Scope& s,Types& t,const Functions& f,std::vector<std::string>& d){
 if(!n)return {};
 if(auto x=std::dynamic_pointer_cast<Identifier>(n)){if(!exists(s,x->name))d.push_back(located(x.get(),"undefined identifier '"+x->name+"'"));return lookup(t,x->name);}
 if(auto x=std::dynamic_pointer_cast<Literal>(n))return x->value=="true"||x->value=="false"?"bool":(x->value.find('.')==std::string::npos?"int":"float");
 if(auto x=std::dynamic_pointer_cast<Binary>(n)){auto l=expr(x->left,s,t,f,d),r=expr(x->right,s,t,f,d);if(x->op=="unary!"){if(r!="bool")d.push_back(located(x.get(),"operator '!' requires a bool operand"));return "bool";}if(x->op=="&&"||x->op=="||"){if(l!="bool"||r!="bool")d.push_back(located(x.get(),"operator '"+x->op+"' requires bool operands"));return "bool";}if(x->op=="<"||x->op==">"||x->op=="<="||x->op==">="){if(commonNumeric(l,r).empty())d.push_back(located(x.get(),"operator '"+x->op+"' requires numeric operands"));return "bool";}if(x->op=="=="||x->op=="!="){if(l!=r&&commonNumeric(l,r).empty())d.push_back(located(x.get(),"incompatible operand types for '"+x->op+"'"));return "bool";}auto result=commonNumeric(l,r);if(result.empty())d.push_back(located(x.get(),"incompatible operand types for '"+x->op+"'"));return result.empty()?l:result;}
 if(auto x=std::dynamic_pointer_cast<Call>(n)){auto it=f.find(x->name);std::vector<std::string> actual;for(auto&a:x->args)actual.push_back(expr(a,s,t,f,d));if(it==f.end()){d.push_back(located(x.get(),"call to undefined function '"+x->name+"'"));return {};}if(actual.size()!=it->second.params.size())d.push_back(located(x.get(),"wrong argument count in call to '"+x->name+"'"));else for(size_t i=0;i<actual.size();++i)if(!compatible(it->second.params[i],actual[i]))d.push_back(located(x.get(),"argument type mismatch in call to '"+x->name+"'"));return it->second.result;}
 return {};
}
void stmt(const NodePtr& n,Scope& s,Types& t,const Functions& f,const std::string& returnType,std::vector<std::string>& d){
 if(auto x=std::dynamic_pointer_cast<VarDecl>(n)){if(s.back().count(x->name))d.push_back(located(x.get(),"duplicate declaration '"+x->name+"'"));else{s.back().insert(x->name);t.back()[x->name]=x->type;}auto actual=expr(x->init,s,t,f,d);if(x->init&&!compatible(x->type,actual))d.push_back(located(x.get(),"initializer type mismatch for '"+x->name+"'"));}
 else if(auto x=std::dynamic_pointer_cast<Assign>(n)){if(!exists(s,x->name))d.push_back(located(x.get(),"undefined identifier '"+x->name+"'"));auto actual=expr(x->value,s,t,f,d),expected=lookup(t,x->name);if(!expected.empty()&&!compatible(expected,actual))d.push_back(located(x.get(),"assignment type mismatch for '"+x->name+"'"));}
 else if(auto x=std::dynamic_pointer_cast<Return>(n)){auto actual=expr(x->value,s,t,f,d);if(returnType.empty())d.push_back(located(x.get(),"return outside function"));else if(!compatible(returnType,actual))d.push_back(located(x.get(),"return type mismatch: expected '"+returnType+"'"));}
 else if(auto x=std::dynamic_pointer_cast<ExprStmt>(n))expr(x->value,s,t,f,d);
 else if(auto x=std::dynamic_pointer_cast<Block>(n)){s.emplace_back();t.emplace_back();for(auto&i:x->items)stmt(i,s,t,f,returnType,d);s.pop_back();t.pop_back();}
 else if(auto x=std::dynamic_pointer_cast<If>(n)){if(expr(x->condition,s,t,f,d)!="bool")d.push_back(located(x.get(),"if condition must have type bool"));stmt(x->thenBranch,s,t,f,returnType,d);if(x->elseBranch)stmt(x->elseBranch,s,t,f,returnType,d);}
 else if(auto x=std::dynamic_pointer_cast<While>(n)){if(expr(x->condition,s,t,f,d)!="bool")d.push_back(located(x.get(),"while condition must have type bool"));stmt(x->body,s,t,f,returnType,d);}
}
}
std::vector<std::string> analyze(const Program& p){
 std::vector<std::string>d;Scope globals(1);Types types(1);Functions functions;std::unordered_set<std::string> definitions;
 for(const auto& item:p.items){
  if(auto f=std::dynamic_pointer_cast<Function>(item)){
   Signature signature;signature.result=f->type;for(auto&param:f->params)signature.params.push_back(param.first);
   auto existing=functions.find(f->name);
   if(existing==functions.end()){
    if(globals[0].count(f->name))d.push_back(located(f.get(),"duplicate declaration '"+f->name+"'"));
    else{globals[0].insert(f->name);types[0][f->name]=f->type;}
    functions.emplace(f->name,signature);
   }else if(!sameSignature(existing->second,signature))d.push_back(located(f.get(),"conflicting declaration of function '"+f->name+"'"));
   if(!f->body){std::unordered_set<std::string> parameterNames;for(auto&param:f->params)if(!parameterNames.insert(param.second).second)d.push_back(located(f.get(),"duplicate parameter '"+param.second+"' in prototype '"+f->name+"'"));continue;}
   if(!definitions.insert(f->name).second)d.push_back(located(f.get(),"duplicate definition of function '"+f->name+"'"));
   Scope local=globals;Types localTypes=types;local.emplace_back();localTypes.emplace_back();
   for(auto&param:f->params){if(local.back().count(param.second))d.push_back(located(f.get(),"duplicate parameter '"+param.second+"' in function '"+f->name+"'"));local.back().insert(param.second);localTypes.back()[param.second]=param.first;}
   for(auto& child:f->body->items)stmt(child,local,localTypes,functions,f->type,d);
  }else stmt(item,globals,types,functions,"",d);
 }
 return d;
}
}
