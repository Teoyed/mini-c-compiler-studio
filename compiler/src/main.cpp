#include "minic/driver.hpp"
#include "minic/ast.hpp"
#include "minic/semantic.hpp"
#include "minic/ir.hpp"
#include "minic/codegen.hpp"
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
 bool symbolMode=argc==3&&std::string(argv[1])=="--symbols";
 bool irMode=argc==3&&std::string(argv[1])=="--ir";
 bool asmMode=argc==3&&std::string(argv[1])=="--asm";
 bool dotMode=argc==3&&std::string(argv[1])=="--ast-dot";
 bool astMode=argc==3&&std::string(argv[1])=="--ast";
 const char* path=(tokenMode||symbolMode||irMode||asmMode||dotMode||astMode)?argv[2]:(argc==2?argv[1]:nullptr);
 if(!path){std::cerr<<"usage: minic [--tokens|--ast|--ast-dot|--symbols|--ir|--asm] <source.mc>\n";return 2;}
 yyin=std::fopen(path,"rb");if(!yyin){std::cerr<<"cannot open source file: "<<path<<'\n';return 2;}
 if(tokenMode){while(true){int t=yylex();if(!t)break;if(t==INVALID){std::fclose(yyin);return 1;}}std::fclose(yyin);for(const auto&t:minic::tokens)std::cout<<t.kind<<'\t'<<t.value<<'\t'<<t.line<<':'<<t.column<<'\n';return 0;}
 minic::reset_driver();int status=yyparse();std::fclose(yyin);
 if(status||!minic::root)return 1;
 if(astMode){std::cout<<minic::root->json()<<'\n';return 0;}
 if(dotMode){std::cout<<minic::to_dot(*minic::root);return 0;}
 auto diagnostics=minic::analyze(*minic::root);
 if(!diagnostics.empty()){for(const auto& d:diagnostics)std::cerr<<"semantic error: "<<d<<'\n';return 1;}
 if(symbolMode){std::cout<<"name\ttype\tkind\tscope\toffset\tparameters\n";for(const auto&s:minic::build_symbols(*minic::root)){std::cout<<s.name<<'\t'<<s.type<<'\t'<<s.kind<<'\t'<<s.scope<<'\t'<<s.offset<<'\t';for(size_t i=0;i<s.parameters.size();++i){if(i)std::cout<<',';std::cout<<s.parameters[i];}std::cout<<'\n';}return 0;}
 if(irMode){for(const auto& line:minic::generate_ir(*minic::root))std::cout<<line<<'\n';return 0;}
 if(asmMode){auto ir=minic::generate_ir(*minic::root);for(const auto& line:minic::generate_assembly(ir))std::cout<<line<<'\n';return 0;}
 std::cout<<minic::root->json()<<'\n';return 0;
}
