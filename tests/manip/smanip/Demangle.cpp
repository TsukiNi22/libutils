/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 16/12/2026 by @author Tsukini

File Name:
##  @file Demangle.cpp

File Description:
##  Unit tests of utils::smanip::demangle
\**************************************************************/

#include "utils.hpp"
#include <gtest/gtest.h>
#include <typeinfo>
#include <string>

using utils::smanip::demangle;

TEST(Demangle, Function) {
    EXPECT_EQ(demangle("_Z3fooi"), "foo(int)");
    EXPECT_EQ(demangle("_ZN5utils6smanip8demangleEPKc"), "utils::smanip::demangle(char const*)");
}

TEST(Demangle, Template) {
    EXPECT_EQ(demangle("_Z3maxIiET_S0_S0_"), "int max<int>(int, int)");
    EXPECT_EQ(demangle(typeid(utils::type::Vector2<int>).name()).find("utils::type::"), 0u);
}

TEST(Demangle, TypeName) {
    EXPECT_EQ(demangle(typeid(int).name()), "int");
    EXPECT_EQ(demangle(typeid(std::bad_cast).name()), "std::bad_cast");
}

TEST(Demangle, PlainCName) {
    EXPECT_EQ(demangle("main"), "main");
    EXPECT_EQ(demangle("open_connection"), "open_connection");
}

TEST(Demangle, Invalid) {
    EXPECT_EQ(demangle("_Zzz not a symbol"), "_Zzz not a symbol");
    EXPECT_EQ(demangle("_Z"), "_Z");
}

TEST(Demangle, Empty) {
    EXPECT_EQ(demangle(""), "");
    EXPECT_EQ(demangle(nullptr), "");
}
