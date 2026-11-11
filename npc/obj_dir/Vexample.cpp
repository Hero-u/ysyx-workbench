// Verilated -*- C++ -*-
// DESCRIPTION: Verilator output: Model implementation (design independent parts)

#include "Vexample__pch.h"

//============================================================
// Constructors

Vexample::Vexample(VerilatedContext* _vcontextp__, const char* _vcname__)
    : Vexample{_vcontextp__, _vcname__, true} {}

Vexample::Vexample(VerilatedContext* _vcontextp__, const char* _vcname__, bool _vcisRoot__)
    : VerilatedModel{*_vcontextp__}
    , vlSymsp{new Vexample__Syms(contextp(), this, _vcname__, _vcisRoot__)}
    , m_evalLoop{*this, /*convergeLimit:*/ 10000}
    , rootp{&(vlSymsp->vlInst.TOP)}
{
    // Register model with the context
    contextp()->addModel(this);
}

Vexample::Vexample(const char* _vcname__)
    : Vexample(Verilated::threadContextp(), _vcname__)
{
}

//============================================================
// Destructor

Vexample::~Vexample() {
    delete vlSymsp;
}

//============================================================
// Evaluation function

#ifdef VL_DEBUG
void Vexample___024root___eval_debug_assertions(Vexample___024root* vlSelf);
#endif  // VL_DEBUG
VL_ATTR_COLD void Vexample___024root___eval_static(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_initial(Vexample___024root* vlSelf);
VL_ATTR_COLD bool Vexample___024root___eval_stl(Vexample___024root* vlSelf, ::CData/*0:0*/ firstIteration);
void Vexample___024root___eval_sample(Vexample___024root* vlSelf);
bool Vexample___024root___eval_ico(Vexample___024root* vlSelf, ::CData/*0:0*/ firstIteration);
bool Vexample___024root___eval_act(Vexample___024root* vlSelf);
bool Vexample___024root___eval_inact(Vexample___024root* vlSelf);
bool Vexample___024root___eval_nba(Vexample___024root* vlSelf);
bool Vexample___024root___eval_obs(Vexample___024root* vlSelf);
bool Vexample___024root___eval_react(Vexample___024root* vlSelf);
void Vexample___024root___eval_postponed(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_final(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__stl(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__ico(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__act(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__nba(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__obs(Vexample___024root* vlSelf);
VL_ATTR_COLD void Vexample___024root___eval_dump_triggers__react(Vexample___024root* vlSelf);

void Vexample::eval_step() {
    VL_DEBUG_IF(VL_DBG_MSGF("+++++TOP Evaluate Vexample::eval_step\n"); );
    m_evalLoop.eval();
}

void Vexample::evalBegin() {
#ifdef VL_DEBUG
    // Debug assertions
    Vexample___024root___eval_debug_assertions(&(vlSymsp->vlInst.TOP));
#endif  // VL_DEBUG
    vlSymsp->__Vm_deleter.deleteAll();
}

void Vexample::evalEnd() {
    // Evaluate cleanup
    Verilated::endOfEval(vlSymsp->__Vm_evalMsgQp);
}

void Vexample::evalStatic() {
    Vexample___024root___eval_static(&(vlSymsp->vlInst.TOP));
}

void Vexample::evalInitial() {
    Vexample___024root___eval_initial(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalStl(bool firstIteration) {
    return Vexample___024root___eval_stl(&(vlSymsp->vlInst.TOP), firstIteration);
}

void Vexample::evalSample() {
    Vexample___024root___eval_sample(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalIco(bool firstIteration) {
    return Vexample___024root___eval_ico(&(vlSymsp->vlInst.TOP), firstIteration);
}

bool Vexample::evalAct() {
    return Vexample___024root___eval_act(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalInact() {
    return Vexample___024root___eval_inact(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalNba() {
    return Vexample___024root___eval_nba(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalObs() {
    return Vexample___024root___eval_obs(&(vlSymsp->vlInst.TOP));
}

bool Vexample::evalReact() {
    return Vexample___024root___eval_react(&(vlSymsp->vlInst.TOP));
}

void Vexample::evalPostponed() {
    Vexample___024root___eval_postponed(&(vlSymsp->vlInst.TOP));
}

void Vexample::evalFinal() {
    Vexample___024root___eval_final(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersStl() {
    Vexample___024root___eval_dump_triggers__stl(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersIco() {
    Vexample___024root___eval_dump_triggers__ico(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersAct() {
    Vexample___024root___eval_dump_triggers__act(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersNba() {
    Vexample___024root___eval_dump_triggers__nba(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersObs() {
    Vexample___024root___eval_dump_triggers__obs(&(vlSymsp->vlInst.TOP));
}

VL_ATTR_COLD void Vexample::dumpTriggersReact() {
    Vexample___024root___eval_dump_triggers__react(&(vlSymsp->vlInst.TOP));
}

//============================================================
// Events and timing
bool Vexample::eventsPending() { return false; }

uint64_t Vexample::nextTimeSlot() {
    VL_FATAL_MT(__FILE__, __LINE__, "", "No delays in the design");
    return 0;
}

//============================================================
// Utilities

const char* Vexample::name() const {
    return vlSymsp->name();
}

//============================================================
// Invoke final blocks

VL_ATTR_COLD void Vexample::final() {
    contextp()->executingFinal(true);
    evalFinal();
    contextp()->executingFinal(false);
}

//============================================================
// Implementations of abstract methods from VerilatedModel

const char* Vexample::hierName() const { return vlSymsp->name(); }
const char* Vexample::modelName() const { return "Vexample"; }
unsigned Vexample::threads() const { return 1; }
void Vexample::prepareClone() const { contextp()->prepareClone(); }
void Vexample::atClone() const {
    contextp()->threadPoolpOnClone();
}
