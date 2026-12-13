// Copyright 2020 Arthur Sonzogni. All rights reserved.
// Use of this source code is governed by the MIT license that can be found in
// the LICENSE file.
#include <ftxui-kitty/dom/node.hpp>  // for Node, Elements

#include "ftxui-kitty/dom/node_decorator.hpp"
#include "ftxui-kitty/dom/requirement.hpp"  // for Requirement
#include "ftxui-kitty/screen/box.hpp"       // for Box

namespace ftxui {

void NodeDecorator::ComputeRequirement() {
  Node::ComputeRequirement();
  requirement_ = children_[0]->requirement();
}

void NodeDecorator::SetBox(Box box) {
  Node::SetBox(box);
  children_[0]->SetBox(box);
}

}  // namespace ftxui
