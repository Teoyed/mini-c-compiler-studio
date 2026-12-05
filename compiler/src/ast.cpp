#include "minic/ast.hpp"
#include <sstream>
#include <typeinfo>
namespace minic {
std::string quote(const std::string& s){std::string o="\"";for(char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else o+=c;}return o+'"';}
std::string Literal::json()const{return "{\"kind\":\"Literal\",\"value\":"+quote(value)+"}";}
std::string Identifier::json()const{return "{\"kind\":\"Identifier\",\"name\":"+quote(name)+"}";}
std::string Call::json()const{std::string s="{\"kind\":\"Call\",\"name\":"+quote(name)+",\"args\":[";for(size_t i=0;i<args.size();++i){if(i)s+=',';s+=args[i]->json();}return s+"]}";}
std::string Binary::json()const{return "{\"kind\":\"BinaryExpr\",\"op\":"+quote(op)+",\"left\":"+left->json()+",\"right\":"+right->json()+"}";}
std::string VarDecl::json()const{return "{\"kind\":\"VarDecl\",\"type\":"+quote(type)+",\"name\":"+quote(name)+",\"init\":"+(init?init->json():"null")+"}";}
std::string Assign::json()const{return "{\"kind\":\"Assign\",\"name\":"+quote(name)+",\"value\":"+value->json()+"}";}
std::string Return::json()const{return "{\"kind\":\"Return\",\"value\":"+(value?value->json():"null")+"}";}
std::string ExprStmt::json()const{return "{\"kind\":\"ExprStmt\",\"value\":"+value->json()+"}";}
std::string If::json()const{return "{\"kind\":\"If\",\"condition\":"+condition->json()+",\"then\":"+thenBranch->json()+",\"else\":"+(elseBranch?elseBranch->json():"null")+"}";}
std::string While::json()const{return "{\"kind\":\"While\",\"condition\":"+condition->json()+",\"body\":"+body->json()+"}";}
std::string Block::json()const{std::string s="{\"kind\":\"Block\",\"items\":[";for(size_t i=0;i<items.size();++i){if(i)s+=',';s+=items[i]->json();}return s+"]}";}
std::string Function::json()const{std::string s="{\"kind\":\"Function\",\"type\":"+quote(type)+",\"name\":"+quote(name)+",\"params\":[";for(size_t i=0;i<params.size();++i){if(i)s+=',';s+="{\"type\":"+quote(params[i].first)+",\"name\":"+quote(params[i].second)+"}";}return s+"],\"body\":"+(body?body->json():"null")+"}";}
std::string Program::json()const{std::string s="{\"kind\":\"Program\",\"items\":[";for(size_t i=0;i<items.size();++i){if(i)s+=',';s+=items[i]->json();}return s+"]}";}
namespace {
std::string dotEscape(std::string s){std::string o;for(char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n')o+="\\n";else o+=c;}return o;}
void dotNode(const Node* n,int parent,std::string edge,std::ostringstream& out,int& next){int id=next++;std::string label="Node";std::vector<const Node*> children;
 if(auto x=dynamic_cast<const Program*>(n)){label="Program";for(auto&a:x->items)children.push_back(a.get());}
 else if(auto x=dynamic_cast<const Function*>(n)){label="Function\\n"+x->type+" "+x->name;if(x->body)children.push_back(x->body.get());}
 else if(auto x=dynamic_cast<const Block*>(n)){label="Block";for(auto&a:x->items)children.push_back(a.get());}
 else if(auto x=dynamic_cast<const VarDecl*>(n)){label="VarDecl\\n"+x->type+" "+x->name;if(x->init)children.push_back(x->init.get());}
 else if(auto x=dynamic_cast<const Assign*>(n)){label="Assign\\n"+x->name;children.push_back(x->value.get());}
 else if(auto x=dynamic_cast<const Return*>(n)){label="Return";if(x->value)children.push_back(x->value.get());}
 else if(auto x=dynamic_cast<const ExprStmt*>(n)){label="ExprStmt";children.push_back(x->value.get());}
 else if(auto x=dynamic_cast<const Binary*>(n)){label="Binary\\n"+x->op;children.push_back(x->left.get());children.push_back(x->right.get());}
 else if(auto x=dynamic_cast<const Identifier*>(n))label="Identifier\\n"+x->name;
 else if(auto x=dynamic_cast<const Literal*>(n))label="Literal\\n"+x->value;
 else if(auto x=dynamic_cast<const Call*>(n)){label="Call\\n"+x->name;for(auto&a:x->args)children.push_back(a.get());}
 else if(auto x=dynamic_cast<const If*>(n)){label="If";children.push_back(x->condition.get());children.push_back(x->thenBranch.get());if(x->elseBranch)children.push_back(x->elseBranch.get());}
 else if(auto x=dynamic_cast<const While*>(n)){label="While";children.push_back(x->condition.get());children.push_back(x->body.get());}
 out<<"  n"<<id<<" [label=\""<<dotEscape(label)<<"\"];\n";if(parent>=0)out<<"  n"<<parent<<" -> n"<<id<<" [label=\""<<edge<<"\"];\n";size_t i=0;for(auto*c:children)dotNode(c,id,std::to_string(i++),out,next);
}
}
std::string to_dot(const Node& n){std::ostringstream o;int next=0;o<<"digraph AST {\n  node [shape=box];\n";dotNode(&n,-1,"",o,next);o<<"}\n";return o.str();}
}
