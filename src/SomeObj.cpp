#include "../include/SomeObj.h"

#include "../include/Repository.h"

// main.cpp only dispatches commands; all real work lives in Repository and
// its collaborators.  A Repository is created per command, which also
// reloads .gitliteignore so edits take effect immediately.

SomeObj::SomeObj() {}

// ---------------- Subtask 1: init / add / commit / rm ----------------

void SomeObj::init() { Repository().init(); }

void SomeObj::add(const std::string& filename) { Repository().add(filename); }

void SomeObj::commit(const std::string& message) { Repository().commit(message); }

void SomeObj::rm(const std::string& filename) { Repository().rm(filename); }

// ---------------- Subtask 2: log / global-log / tag ----------------

void SomeObj::log() { Repository().log(); }

void SomeObj::globalLog() { Repository().globalLog(); }

void SomeObj::listTags() { Repository().listTags(); }

void SomeObj::tag(const std::string& name) { Repository().tag(name); }

void SomeObj::tag(const std::string& name, const std::string& revision) {
    Repository().tag(name, revision);
}

// ---------------- Subtask 3: status / branch / rm-branch ----------------

void SomeObj::status() { Repository().status(); }

void SomeObj::branch(const std::string& name) { Repository().branch(name); }

void SomeObj::rmBranch(const std::string& name) { Repository().rmBranch(name); }

// ---------------- Subtask 4: checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string& name) {
    Repository().checkoutBranch(name);
}

void SomeObj::checkoutFile(const std::string& filename) {
    Repository().checkoutFile(filename);
}

void SomeObj::checkoutFileInCommit(const std::string& revision,
                                   const std::string& filename) {
    Repository().checkoutFileInCommit(revision, filename);
}

void SomeObj::reset(const std::string& revision) { Repository().reset(revision); }

// ---------------- Subtask 5: merge ----------------

void SomeObj::merge(const std::string& name) { Repository().merge(name); }

// ---------------- Bonus-1: remotes ----------------

void SomeObj::addRemote(const std::string& name, const std::string& path) {
    Repository().addRemote(name, path);
}

void SomeObj::rmRemote(const std::string& name) { Repository().rmRemote(name); }

void SomeObj::push(const std::string& name, const std::string& branch) {
    Repository().push(name, branch);
}

void SomeObj::fetch(const std::string& name, const std::string& branch) {
    Repository().fetch(name, branch);
}

void SomeObj::pull(const std::string& name, const std::string& branch) {
    Repository().pull(name, branch);
}

// ---------------- Bonus-2: diff / show ----------------

void SomeObj::diff() { Repository().diff(); }

void SomeObj::diffWithCommit(const std::string& revision) {
    Repository().diffWithCommit(revision);
}

void SomeObj::diffBetween(const std::string& revision1,
                          const std::string& revision2) {
    Repository().diffBetween(revision1, revision2);
}

void SomeObj::show() { Repository().show(); }

void SomeObj::show(const std::string& revision) {
    Repository().show(revision);
}
