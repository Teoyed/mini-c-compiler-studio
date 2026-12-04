#include "minic/driver.hpp"
#include "minic/ast.hpp"
#include "parser.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
namespace minic { std::vector<Token> tokens; std::shared_ptr<Program> root; int line_num=1,column_num=1; void reset_driver(){tokens.clear();root.reset();line_num=1;column_num=1;} }
extern FILE* yyin;
int yyparse(void);
int main(int argc,char**argv){
 if(argc!=2){std::cerr<<"usage: minic <source.mc>\n";return 2;}
 yyin=std::fopen(argv[1],"rb");if(!yyin){std::cerr<<"cannot open source file: "<<argv[1]<<'\n';return 2;}
 minic::reset_driver();int status=yyparse();std::fclose(yyin);
 if(status||!minic::root)return 1;
 std::cout<<minic::root->json()<<'\n';return 0;
}
