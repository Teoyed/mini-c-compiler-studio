#include "minic/ast.hpp"
#include <sstream>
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
std::string Function::json()const{std::string s="{\"kind\":\"Function\",\"type\":"+quote(type)+",\"name\":"+quote(name)+",\"params\":[";for(size_t i=0;i<params.size();++i){if(i)s+=',';s+="{\"type\":"+quote(params[i].first)+",\"name\":"+quote(params[i].second)+"}";}return s+"],\"body\":"+body->json()+"}";}
std::string Program::json()const{std::string s="{\"kind\":\"Program\",\"items\":[";for(size_t i=0;i<items.size();++i){if(i)s+=',';s+=items[i]->json();}return s+"]}";}
}
