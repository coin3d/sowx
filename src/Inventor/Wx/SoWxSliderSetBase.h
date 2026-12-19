/**************************************************************************\
 * BSD 3-Clause License
 *
 * Copyright (c) 2023-2026, Fabrizio Morciano
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
\**************************************************************************/

#ifndef SOWX_SOWXSLIDERSETBASE_H
#define SOWX_SOWXSLIDERSETBASE_H

// Base of the slider sets, as SoXtSliderSetBase: a component that edits the
// fields of a node.

#include <Inventor/Wx/SoWxComponent.h>

class SoNode;

class SOWX_DLL_API SoWxSliderSetBase : public SoWxComponent {
  SOWX_OBJECT_ABSTRACT_HEADER(SoWxSliderSetBase, SoWxComponent);

public:
  // The node to edit (ref'ed while edited); NULL: none. A node of a type
  // that the slider set does not edit is refused.
  virtual void setNode(SoNode * newNode);
  SoNode * getNode(void) const;

  // The size the slider set needs.
  virtual void getLayoutSize(int & width, int & height);

  virtual void show(void);

protected:
  SoWxSliderSetBase(wxWindow * parent, const char * name, SbBool embed,
                    SoNode * editNode);
  ~SoWxSliderSetBase();

  // Can the slider set edit this node?
  virtual SbBool isNodeAccepted(SoNode * node) const = 0;
  // A new node (setNode()), or a field of the node changed.
  virtual void nodeSet(void);
  virtual void nodeChanged(void);

  // TRUE while the slider set itself changes the node: its own changes are
  // not reported by nodeChanged().
  void setChangingNode(SbBool changing);

  SoNode * editNode;

private:
  class SoWxSliderSetBaseP * pimpl;
  friend class SoWxSliderSetBaseP;
};

#endif // !SOWX_SOWXSLIDERSETBASE_H
