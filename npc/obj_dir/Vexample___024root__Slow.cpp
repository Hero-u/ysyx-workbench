// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Design implementation internals
// See Vexample.h for the primary calling header

#include "Vexample__pch.h"

void Vexample___024root___ctor_var_reset(Vexample___024root* vlSelf);

void Vexample___024root__ctor(Vexample___024root* vlSelf, Vexample__Syms* symsp, const char* namep) {
    vlSelf->vlSymsp = symsp;
    vlSelf->vlNamep = strdup(namep);
    // Construct members
    // Reset structure values
    Vexample___024root___ctor_var_reset(vlSelf);
}

Vexample___024root::Vexample___024root(Vexample__Syms* symsp, const char* namep) {
    Vexample___024root__ctor(this, symsp, namep);
}

void Vexample___024root__dtor(Vexample___024root* vlSelf) {
    // Destroy members
    VL_DO_DANGLING(std::free(const_cast<char*>(vlSelf->vlNamep)), vlSelf->vlNamep);
}

Vexample___024root::~Vexample___024root() {
    Vexample___024root__dtor(this);
}
