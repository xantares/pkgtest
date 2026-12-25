/* Self-contained SCIP MINLP example (public CallableLibrary API, SCIP >= 9).
 *
 * Model (mixed-integer nonlinear program):
 *
 *   minimize    t
 *   subject to  t = (x - n)^2 + 0.5*(n - 3)^2 + 0.3*(1 - cos(x - n))
 *               0 <= x <= 2.5        (continuous)
 *               n in {0, 1, 2, 3}    (integer)
 *               t >= 0               (auxiliary variable carrying the
 *                                     nonlinear objective, since a SCIP
 *                                     objective is linear in the variables)
 *
 * Known global optimum: enumerating the four integer values, the best
 * objective for each n is 4.5 (n=0, x=0), 2.0 (n=1, x=1), 0.5 (n=2, x=2)
 * and, for n=3, the objective decreases over the whole x-range (its
 * derivative 2*(x-3) + 0.3*sin(x-3) stays negative on [0, 2.5]), so the
 * optimum is at the bound x = 2.5:
 *
 *   x* = 2.5,  n* = 3,  t* = 0.25 + 0.3*(1 - cos(0.5)) ~= 0.286725232
 *
 * The program builds this model, solves it with SCIP, and exits nonzero
 * unless SCIP proves optimality and returns the expected point.
 */

#include <stdio.h>
#include <math.h>

#include "scip/scip.h"
#include "scip/scipdefplugins.h"

#define TOL 1e-3          /* tolerance for the checks against x*, n*, t* */
#define XUB 2.5           /* upper bound on x */

/** expected optimal objective value at (x, n) = (2.5, 3):
 *  (2.5-3)^2 + 0.5*(3-3)^2 + 0.3*(1-cos(2.5-3)) */
static double expectedObj(void)
{
   double d = XUB - 3.0;
   return d * d + 0.3 * (1.0 - cos(d));
}

static SCIP_RETCODE run(void)
{
   SCIP* scip;
   SCIP_VAR* x;          /* continuous x in [0, 2.5] */
   SCIP_VAR* n;          /* integer n in [0, 3] */
   SCIP_VAR* t;          /* auxiliary t >= 0, objective coefficient 1 */
   SCIP_CONS* def_t;     /* nonlinear constraint defining t */
   SCIP_EXPR* xexpr;     /* expression for x */
   SCIP_EXPR* nexpr;     /* expression for n */
   SCIP_EXPR* texpr;     /* expression for t */
   SCIP_EXPR* diff;      /* x - n */
   SCIP_EXPR* powdiff;   /* (x - n)^2 */
   SCIP_EXPR* cosdiff;   /* cos(x - n) */
   SCIP_EXPR* nminus3;   /* n - 3 */
   SCIP_EXPR* pown;      /* (n - 3)^2 */
   SCIP_EXPR* rhs;       /* (x-n)^2 - 0.3*cos(x-n) + 0.3 + 0.5*(n-3)^2 */
   SCIP_EXPR* expr;      /* rhs - t */
   SCIP_Real coefs[3];
   SCIP_Real diffcoefs[2] = { 1.0, -1.0 };
   SCIP_Real sumcoefs[2] = { 1.0, -1.0 };
   SCIP_SOL* sol;
   SCIP_STATUS status;
   SCIP_Real xval;
   SCIP_Real nval;
   SCIP_Real tval;
   SCIP_Real expected;
   int failed;

   SCIP_CALL( SCIPcreate(&scip) );
   SCIP_CALL( SCIPincludeDefaultPlugins(scip) );

   /* create empty problem */
   SCIP_CALL( SCIPcreateProbBasic(scip, "tiny_minlp") );

   /* create variables: objective is minimize t, hence its cost is 1 */
   SCIP_CALL( SCIPcreateVarBasic(scip, &x, "x", 0.0, XUB, 0.0, SCIP_VARTYPE_CONTINUOUS) );
   SCIP_CALL( SCIPcreateVarBasic(scip, &n, "n", 0.0, 3.0, 0.0, SCIP_VARTYPE_INTEGER) );
   SCIP_CALL( SCIPcreateVarBasic(scip, &t, "t", 0.0, SCIPinfinity(scip), 1.0, SCIP_VARTYPE_CONTINUOUS) );

   /* add variables to problem */
   SCIP_CALL( SCIPaddVar(scip, x) );
   SCIP_CALL( SCIPaddVar(scip, n) );
   SCIP_CALL( SCIPaddVar(scip, t) );

   /* create variable expressions */
   SCIP_CALL( SCIPcreateExprVar(scip, &xexpr, x, NULL, NULL) );
   SCIP_CALL( SCIPcreateExprVar(scip, &nexpr, n, NULL, NULL) );
   SCIP_CALL( SCIPcreateExprVar(scip, &texpr, t, NULL, NULL) );

   /* create x - n */
   SCIP_CALL( SCIPcreateExprSum(scip, &diff, 2, (SCIP_EXPR*[]){ xexpr, nexpr }, diffcoefs, 0.0, NULL, NULL) );

   /* create (x - n)^2 and cos(x - n) */
   SCIP_CALL( SCIPcreateExprPow(scip, &powdiff, diff, 2.0, NULL, NULL) );
   SCIP_CALL( SCIPcreateExprCos(scip, &cosdiff, diff, NULL, NULL) );

   /* create (n - 3)^2 */
   SCIP_CALL( SCIPcreateExprSum(scip, &nminus3, 1, &nexpr, NULL, -3.0, NULL, NULL) );
   SCIP_CALL( SCIPcreateExprPow(scip, &pown, nminus3, 2.0, NULL, NULL) );

   /* create (x-n)^2 + 0.5*(n-3)^2 + 0.3*(1 - cos(x-n)) */
   coefs[0] = 1.0;
   coefs[1] = 0.5;
   coefs[2] = -0.3;
   SCIP_CALL( SCIPcreateExprSum(scip, &rhs, 3, (SCIP_EXPR*[]){ powdiff, pown, cosdiff }, coefs, 0.3, NULL, NULL) );

   /* create rhs - t, which has to be 0 */
   SCIP_CALL( SCIPcreateExprSum(scip, &expr, 2, (SCIP_EXPR*[]){ rhs, texpr }, sumcoefs, 0.0, NULL, NULL) );

   /* create the nonlinear constraint rhs - t == 0 */
   SCIP_CALL( SCIPcreateConsBasicNonlinear(scip, &def_t, "def_t", expr, 0.0, 0.0) );

   /* release expressions (the constraint captured the top-level one) */
   SCIP_CALL( SCIPreleaseExpr(scip, &expr) );
   SCIP_CALL( SCIPreleaseExpr(scip, &rhs) );
   SCIP_CALL( SCIPreleaseExpr(scip, &pown) );
   SCIP_CALL( SCIPreleaseExpr(scip, &nminus3) );
   SCIP_CALL( SCIPreleaseExpr(scip, &cosdiff) );
   SCIP_CALL( SCIPreleaseExpr(scip, &powdiff) );
   SCIP_CALL( SCIPreleaseExpr(scip, &diff) );
   SCIP_CALL( SCIPreleaseExpr(scip, &texpr) );
   SCIP_CALL( SCIPreleaseExpr(scip, &nexpr) );
   SCIP_CALL( SCIPreleaseExpr(scip, &xexpr) );

   /* add constraint to problem */
   SCIP_CALL( SCIPaddCons(scip, def_t) );

   SCIPinfoMessage(scip, NULL, "Original problem:\n");
   SCIP_CALL( SCIPprintOrigProblem(scip, NULL, "cip", FALSE) );

   /* solve */
   SCIPinfoMessage(scip, NULL, "\nSolving...\n");
   SCIP_CALL( SCIPsolve(scip) );

   status = SCIPgetStatus(scip);
   failed = (status != SCIP_STATUS_OPTIMAL) || (SCIPgetNSols(scip) == 0);

   xval = nval = tval = 0.0;
   if( !failed )
   {
      sol = SCIPgetBestSol(scip);
      xval = SCIPgetSolVal(scip, sol, x);
      nval = SCIPgetSolVal(scip, sol, n);
      tval = SCIPgetSolVal(scip, sol, t);
   }

   /* release variables and constraint (the problem captured them) */
   SCIP_CALL( SCIPreleaseCons(scip, &def_t) );
   SCIP_CALL( SCIPreleaseVar(scip, &t) );
   SCIP_CALL( SCIPreleaseVar(scip, &n) );
   SCIP_CALL( SCIPreleaseVar(scip, &x) );

   expected = expectedObj();

   printf("status=%d  x=%.10g (expected %g)  n=%.10g (expected 3)  "
          "t=%.10g (expected %.10g)\n",
         (int)status, (double)xval, XUB, (double)nval, (double)tval, expected);

   if( failed
       || fabs(xval - XUB) > TOL
       || fabs(nval - 3.0) > TOL
       || fabs(tval - expected) > TOL )
   {
      fprintf(stderr, "FAIL: solution does not match the known optimum\n");
      SCIP_CALL( SCIPfree(&scip) );
      return SCIP_ERROR;
   }

   printf("OK: SCIP proved the known MINLP optimum x=2.5, n=3, t=%.10g\n", expected);

   SCIP_CALL( SCIPfree(&scip) );

   return SCIP_OKAY;
}

int main(void)
{
   SCIP_RETCODE retcode = run();

   if( retcode != SCIP_OKAY )
   {
      SCIPprintError(retcode);
      return 1;
   }

   return 0;
}
