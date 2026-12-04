#include "minic/driver.hpp"
#include "minic/ast.hpp"
#include "minic/semantic.hpp"
#include "parser.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
namespace minic { std::vector<Token> tokens; std::shared_ptr<Program> root; int line_num=1,column_num=1; void reset_driver(){tokens.clear();root.reset();line_num=1;column_num=1;} }
extern FILE* yyin;
int yyparse(void);
int yylex(void);
int main(int argc,char**argv){
 bool tokenMode=argc==3&&std::string(argv[1])=="--tokens";
 const char* path=tokenMode?argv[2]:(argc==2?argv[1]:nullptr);
 if(!path){std::cerr<<"usage: minic [--tokens] <source.mc>\n";return 2;}
 yyin=std::fopen(path,"rb");if(!yyin){std::cerr<<"cannot open source file: "<<path<<'\n';return 2;}
 if(tokenMode){while(true){int t=yylex();if(!t)break;if(t==INVALID){std::fclose(yyin);return 1;}}std::fclose(yyin);for(const auto&t:minic::tokens)std::cout<<t.kind<<'\t'<<t.value<<'\t'<<t.line<<':'<<t.column<<'\n';return 0;}
 minic::reset_driver();int status=yyparse();std::fclose(yyin);
 if(status||!minic::root)return 1;
 auto diagnostics=minic::analyze(*minic::root);
 if(!diagnostics.empty()){for(const auto& d:diagnostics)std::cerr<<"semantic error: "<<d<<'\n';return 1;}
 std::cout<<minic::root->json()<<'\n';return 0;
}
