#include "minic/semantic.hpp"
#include <unordered_set>
namespace minic {
namespace {
using Scope=std::vector<std::unordered_set<std::string>>;
bool exists(const Scope& s,const std::string& n){for(auto i=s.rbegin();i!=s.rend();++i)if(i->count(n))return true;return false;}
void expr(const NodePtr& n,Scope& s,std::vector<std::string>& d){
 if(auto x=std::dynamic_pointer_cast<Identifier>(n)){if(!exists(s,x->name))d.push_back("undefined identifier '"+x->name+"'");}
 else if(auto x=std::dynamic_pointer_cast<Binary>(n)){expr(x->left,s,d);expr(x->right,s,d);}
 else if(auto x=std::dynamic_pointer_cast<Call>(n)){for(auto&a:x->args)expr(a,s,d);}
}
void stmt(const NodePtr& n,Scope& s,std::vector<std::string>& d){
 if(auto x=std::dynamic_pointer_cast<VarDecl>(n)){if(s.back().count(x->name))d.push_back("duplicate declaration '"+x->name+"'");else s.back().insert(x->name);expr(x->init,s,d);}
 else if(auto x=std::dynamic_pointer_cast<Assign>(n)){if(!exists(s,x->name))d.push_back("undefined identifier '"+x->name+"'");expr(x->value,s,d);}
 else if(auto x=std::dynamic_pointer_cast<Return>(n))expr(x->value,s,d);
 else if(auto x=std::dynamic_pointer_cast<ExprStmt>(n))expr(x->value,s,d);
 else if(auto x=std::dynamic_pointer_cast<Block>(n)){s.emplace_back();for(auto&i:x->items)stmt(i,s,d);s.pop_back();}
 else if(auto x=std::dynamic_pointer_cast<If>(n)){expr(x->condition,s,d);stmt(x->thenBranch,s,d);if(x->elseBranch)stmt(x->elseBranch,s,d);}
 else if(auto x=std::dynamic_pointer_cast<While>(n)){expr(x->condition,s,d);stmt(x->body,s,d);}
}
}
std::vector<std::string> analyze(const Program& p){std::vector<std::string>d;Scope globals(1);for(const auto& item:p.items){if(auto f=std::dynamic_pointer_cast<Function>(item)){if(globals[0].count(f->name))d.push_back("duplicate declaration '"+f->name+"'");globals[0].insert(f->name);Scope local=globals;local.emplace_back();for(auto&param:f->params){if(local.back().count(param.second))d.push_back("duplicate declaration '"+param.second+"'");local.back().insert(param.second);}for(auto& child:f->body->items)stmt(child,local,d);}else stmt(item,globals,d);}return d;}
}
