#pragma once
namespace Failure {
// Only explicitly committed campaign requirements may cause an objective failure.
enum class Reason {None,Life,RequiredHostage,EscapeExpired};
enum class Choice {Continue,Exit};
struct Layout{
    static constexpr unsigned RecordRows=4;
    static constexpr float Title=.16f,Cause=.29f,Radio=.34f,Record=.405f,RecordStep=.034f;
    static constexpr float Menu=.61f,MenuStep=.095f,MenuHeight=.078f,Controls=.84f,Preserved=.90f;
};
static_assert(Layout::Record+Layout::RecordRows*Layout::RecordStep<Layout::Menu);
static_assert(Layout::Menu+Layout::MenuStep+Layout::MenuHeight<Layout::Controls);
constexpr Reason Classify(bool lifeEmpty,bool mandatoryHostageLost,bool canonicalEscapeExpired){
    return lifeEmpty?Reason::Life:mandatoryHostageLost?Reason::RequiredHostage:canonicalEscapeExpired?Reason::EscapeExpired:Reason::None;
}
struct Flow{
    Reason Cause=Reason::None;
    Choice Selected=Choice::Continue;
    bool Committed=false;
    bool Active()const{return Cause!=Reason::None;}
    bool Start(Reason reason){
        if(Active()||reason==Reason::None)return false;
        Cause=reason;Selected=Choice::Continue;Committed=false;return true;
    }
    void Navigate(){if(Active()&&!Committed)Selected=Selected==Choice::Continue?Choice::Exit:Choice::Continue;}
    bool Confirm(){if(!Active()||Committed)return false;Committed=true;return true;}
    void RetryInput(){if(Active())Committed=false;}
};
}
