/* Test of the Uno nonlinear optimization solver (https://github.com/cvanaret/Uno)
 * through its C API, on the HS015 problem:
 *
 *   min  100*(x2 - x1^2)^2 + (1 - x1)^2
 *   s.t. x1*x2 >= 1, x1 + x2^2 >= 0, x1 <= 0.5
 *
 * whose solution is x = (0.5, 2) with objective value 306.5.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "uno/Uno_C_API.h"

static uno_int objective_function(uno_int number_variables, const double *x, double *objective_value,
                                  uno_evaluation_context *context, void *user_data)
{
    (void)number_variables;
    (void)context;
    (void)user_data;
    *objective_value = 100. * pow(x[1] - pow(x[0], 2.), 2.) + pow(1. - x[0], 2.);
    return 0;
}

static uno_int objective_gradient(uno_int number_variables, const double *x, double *gradient,
                                  uno_evaluation_context *context, void *user_data)
{
    (void)number_variables;
    (void)context;
    (void)user_data;
    gradient[0] = 400. * pow(x[0], 3.) - 400. * x[0] * x[1] + 2. * x[0] - 2.;
    gradient[1] = 200. * (x[1] - pow(x[0], 2.));
    return 0;
}

static uno_int constraint_functions(uno_int number_variables, uno_int number_constraints, const double *x,
                                    double *constraint_values, uno_evaluation_context *context, void *user_data)
{
    (void)number_variables;
    (void)number_constraints;
    (void)context;
    (void)user_data;
    constraint_values[0] = x[0] * x[1];
    constraint_values[1] = x[0] + pow(x[1], 2.);
    return 0;
}

static uno_int jacobian(uno_int number_variables, uno_int number_constraints, uno_int number_jacobian_nonzeros,
                        const double *x, double *jacobian_values, uno_evaluation_context *context, void *user_data)
{
    (void)number_variables;
    (void)number_constraints;
    (void)number_jacobian_nonzeros;
    (void)context;
    (void)user_data;
    jacobian_values[0] = x[1];
    jacobian_values[1] = 1.;
    jacobian_values[2] = x[0];
    jacobian_values[3] = 2. * x[1];
    return 0;
}

static int check_status(uno_int status, const char *what)
{
    if (status != UNO_STATUS_SUCCESS) {
        fprintf(stderr, "%s failed: %s (%d)\n", what, uno_status_message(status), (int)status);
        return 1;
    }
    return 0;
}

int main(void)
{
    uno_int major, minor, patch;
    uno_get_version(&major, &minor, &patch);
    printf("Uno v%d.%d.%d\n", (int)major, (int)minor, (int)patch);

    double variables_lower_bounds[] = {-INFINITY, -INFINITY};
    double variables_upper_bounds[] = {0.5, INFINITY};
    double constraints_lower_bounds[] = {1., 0.};
    double constraints_upper_bounds[] = {INFINITY, INFINITY};
    uno_int jacobian_row_indices[] = {0, 1, 0, 1};
    uno_int jacobian_column_indices[] = {0, 0, 1, 1};
    double x0[] = {-2., 1.};

    uno_model *model = NULL;
    uno_solver *solver = NULL;
    int ret = 1;

    if (check_status(uno_create_model(UNO_PROBLEM_NONLINEAR, 2, variables_lower_bounds, variables_upper_bounds,
                                      UNO_ZERO_BASED_INDEXING, &model),
                     "uno_create_model"))
        goto done;
    uno_set_model_name(model, "hs015");
    uno_set_objective(model, UNO_MINIMIZE, objective_function, objective_gradient);
    uno_set_constraints(model, 2, constraint_functions, constraints_lower_bounds, constraints_upper_bounds, 4,
                        jacobian_row_indices, jacobian_column_indices, jacobian);
    uno_set_initial_primal_iterate(model, x0);

    if (check_status(uno_create_solver(&solver), "uno_create_solver"))
        goto done;
    /* filterslp: sequential linear programming (LP subproblems) */
    if (check_status(uno_set_solver_preset(solver, "filterslp"), "uno_set_solver_preset"))
        goto done;
    uno_set_solver_bool_option(solver, "print_solution", true);

    if (check_status(uno_optimize(solver, model), "uno_optimize"))
        goto done;

    {
        const char *method = NULL;
        uno_int optimization_status = UNO_OPTIMIZATION_ALGORITHMIC_ERROR;
        uno_int solution_status = UNO_SOLUTION_NOT_OPTIMAL;
        double objective = 0.;
        double solution[2] = {0., 0.};

        if (check_status(uno_get_method_description(solver, &method), "uno_get_method_description") ||
            check_status(uno_get_optimization_status(solver, &optimization_status), "uno_get_optimization_status") ||
            check_status(uno_get_solution_status(solver, &solution_status), "uno_get_solution_status") ||
            check_status(uno_get_solution_objective(solver, &objective), "uno_get_solution_objective") ||
            check_status(uno_get_primal_solution(solver, 2, solution), "uno_get_primal_solution"))
            goto done;

        printf("Method used: %s\n", method);
        printf("Solution objective = %g\n", objective);
        printf("Primal solution: %g %g\n", solution[0], solution[1]);

        if (optimization_status != UNO_OPTIMIZATION_SUCCESS || solution_status != UNO_SOLUTION_FEASIBLE_KKT_POINT) {
            fprintf(stderr, "Uno did not solve the problem (optimization status %d, solution status %d)\n",
                    (int)optimization_status, (int)solution_status);
            goto done;
        }
        if (fabs(objective - 306.5) > 1e-4 || fabs(solution[0] - 0.5) > 1e-4 || fabs(solution[1] - 2.) > 1e-4) {
            fprintf(stderr, "Unexpected solution: objective %g, x = (%g, %g), expected (0.5, 2) with objective 306.5\n",
                    objective, solution[0], solution[1]);
            goto done;
        }
    }
    ret = 0;

done:
    if (solver)
        uno_destroy_solver(solver);
    if (model)
        uno_destroy_model(model);
    return ret;
}
