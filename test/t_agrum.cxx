
/***************************************************************************
 *   Copyright (C) 2017 by Pierre-Henri WUILLEMIN and Christophe GONZALES   *
 *   {prenom.nom}_at_lip6.fr                                               *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <agrum/BN/BayesNet.h>
#include <agrum/BN/algorithms/essentialGraph.h>
#include <agrum/BN/inference/lazyPropagation.h>
#include <agrum/base/multidim/instantiation.h>
#include <agrum/base/multidim/tensor.h>
#include <agrum/base/variables/discretizedVariable.h>
#include <agrum/base/variables/labelizedVariable.h>
#include <agrum/base/variables/rangeVariable.h>

#define TS_ASSERT_EQUALS(x, y) { if (x != y) { std::ostringstream oss; oss << "got: " << x << " expected: " << y; throw std::invalid_argument(oss.str()); } }

  class EssentialGraphTestSuite {
    public:
    void testChain() {
      auto bn = gum::BayesNet< int >::fastPrototype("a->b->c");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 3u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 0u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 2u);
    }

    void testVstructure() {
      auto bn = gum::BayesNet< int >::fastPrototype("a->b;c->b");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 3u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 2u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 0u);
    }
    void testCaseD() {
      auto bn =
        gum::BayesNet< int >::fastPrototype("a->b;c1->b;c2->b;a->c1;a->c2");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 4u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 3u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 2u);
    }

    void testNotebook1() {
      auto bn = gum::BayesNet< int >::fastPrototype(
        "A->B->C->D;E->B;F->G->D;F->H->I;E->J->K->I->M;K->L");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 13u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 8u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 5u);
    }
    void testNotebook2() {
      auto bn = gum::BayesNet< int >::fastPrototype("A->B;C->B;C->D;B->D;A->C");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 4u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 0u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 5u);
    }
    void testNotebook3() {
      auto bn = gum::BayesNet< int >::fastPrototype("Z->X->U;Y->X;Y->W");
      auto eg = gum::EssentialGraph(bn);

      TS_ASSERT_EQUALS(eg.size(), 5u);
      TS_ASSERT_EQUALS(eg.sizeArcs(), 3u);
      TS_ASSERT_EQUALS(eg.sizeEdges(), 1u);
    }
  };


static void test_order()
{
  gum::BayesNet<double> bn;
  bn.add(gum::RangeVariable("A", "A", 0, 1));
  bn.add(gum::RangeVariable("G", "G", 0, 3));
  bn.addArc("A", "G");
  bn.generateCPTs();

  // Set deterministic CPTs (generateCPTs() alone would fill them randomly).
  // Entries are addressed through an Instantiation read by variable name, so
  // this does not depend on the (unspecified) order of a tensor's variables.
  //   P(A)        = {0.3, 0.7}
  //   P(G|A=0)    = {0.1, 0.2, 0.3, 0.4}
  //   P(G|A=1)    = {0.4, 0.3, 0.2, 0.1}
  {
    const auto& cptA = bn.cpt("A");
    gum::Instantiation inst(cptA);
    for (inst.setFirst(); !inst.end(); inst.inc())
      cptA.set(inst, inst.val("A") == 0 ? 0.3 : 0.7);
  }
  {
    const auto& cptG = bn.cpt("G");
    const double p[2][4] = {{0.1, 0.2, 0.3, 0.4}, {0.4, 0.3, 0.2, 0.1}};
    gum::Instantiation inst(cptG);
    for (inst.setFirst(); !inst.end(); inst.inc())
      cptG.set(inst, p[inst.val("A")][inst.val("G")]);
  }

  // With evidence G=1: P(G=1) = 0.3*0.2 + 0.7*0.3 = 0.27, so
  // P(A=0|G=1) = 0.06/0.27 = 2/9. The joint-posterior tensor over the
  // NodeSet {0,1} may order its variables either way round, hence the check
  // goes through the named marginal posterior("A") instead of raw positions.
  const double expected = 0.3 * 0.2 / (0.3 * 0.2 + 0.7 * 0.3);
  for (int i = 0; i < 30; ++i)
  {
    gum::LazyPropagation<double> ie(&bn);
    ie.addJointTarget({0, 1});
    ie.addEvidence("G", 1);
    ie.makeInference();

    const auto& post = ie.posterior("A");
    gum::Instantiation inst(post);
    double pA0 = -1.0;
    for (inst.setFirst(); !inst.end(); inst.inc())
      if (inst.val("A") == 0)
        pA0 = post.get(inst);

    if (std::abs(pA0 - expected) > 1e-6)
    {
      std::ostringstream oss;
      oss << "P(A=0|G=1): got " << pA0 << " expected " << expected;
      throw std::invalid_argument(oss.str());
    }
  }
  std::cout << "P(A=0|G=1) = " << expected << " (checked over 30 inferences)" << std::endl;
}

int main()
{
  try
  {
    EssentialGraphTestSuite egts;
    egts.testChain();
    egts.testVstructure();
    egts.testCaseD();
    egts.testNotebook1();
    egts.testNotebook2();
    egts.testNotebook3();
    test_order();
  }
  catch (const std::exception& e)
  {
    std::cerr << "FAIL: " << e.what() << std::endl;
    return 1;
  }
  return 0;
}
