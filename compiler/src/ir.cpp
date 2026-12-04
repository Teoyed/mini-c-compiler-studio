#include "minic/ir.hpp"
namespace minic {
namespace {
struct Generator {
 int temp=0,label=0; std::vector<std::string> code;
 std::string expr(const NodePtr& n){
  if(auto x=std::dynamic_pointer_cast<Literal>(n))return x->value;
  if(auto x=std::dynamic_pointer_cast<Identifier>(n))return x->name;
  if(auto x=std::dynamic_pointer_cast<Call>(n)){std::string args;for(auto&a:x->args){auto v=expr(a);code.push_back("param "+v);}auto t="t"+std::to_string(++temp);code.push_back(t+" = call "+x->name+", "+std::to_string(x->args.size()));return t;}
  if(auto x=std::dynamic_pointer_cast<Binary>(n)){auto l=expr(x->left),r=expr(x->right),t="t"+std::to_string(++temp);code.push_back(t+" = "+l+" "+(x->op=="unary-"?"-":x->op)+" "+r);return t;}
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
std::vector<std::string> generate_ir(const Program& p){Generator g;for(auto&i:p.items){if(auto f=std::dynamic_pointer_cast<Function>(i)){g.code.push_back(f->name+":");for(auto&c:f->body->items)g.stmt(c);}else g.stmt(i);}return g.code;}
}
