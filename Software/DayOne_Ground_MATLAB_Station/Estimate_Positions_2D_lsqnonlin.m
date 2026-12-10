
function [P, dFit, residuals, rmse] = Estimate_Positions_2D_lsqnonlin(d, N)
% Estimate N 2D points from measured pairwise distances.
%
% INPUT:
%   d       M-element vector of distances, in the order:
%           d01, d02, ..., d0(N-1), d12, d13, ...
%
%   N       Number of points (at least 3).
%           Optional only when all pairwise distances are supplied.
%
% OUTPUT:
%   P         N-by-2 estimated coordinates
%   dFit      M-by-1 fitted distances
%   residuals M-by-1 residuals (fitted - measured)
%   rmse      Root mean square distance residual
%
% Requires Optimization Toolbox.

    validateattributes(d, {'numeric'}, ...
        {'real','finite','vector','nonempty','positive'});

    d = double(d(:));
    M = numel(d);

    % Infer N only when all pairwise distances are supplied.
    if nargin < 2 || isempty(N)
        N = round((1 + sqrt(1 + 8*M))/2);

        if N*(N-1)/2 ~= M
            error(['N must be specified when the measurements ', ...
                   'do not contain all pairwise distances.']);
        end
    end

    validateattributes(N, {'numeric'}, ...
        {'real','finite','scalar','integer','>=',3});

    N = double(N);

    if M < 3
        error('At least three distance measurements are required.');
    end

    if M > N*(N-1)/2
        error('Too many measurements for N points without repetition.');
    end

    if exist('lsqnonlin','file') ~= 2
        error('This function requires the Optimization Toolbox.');
    end

    % All pairs in the required ordering.
    allPairs = nchoosek(1:N, 2);
    pairs = allPairs(1:M, :);

    % Remove three rigid-body degrees of freedom:
    % P(1,:) = [0 0]
    % P(2,:) = [x2 0]
    % Remaining points have unrestricted 2D coordinates.
    nVars = 2*N - 3;

    lb = -Inf(nVars,1);
    ub =  Inf(nVars,1);

    lb(1) = 1e-9;  % x-coordinate of point 2

    opts = optimoptions('lsqnonlin', ...
        'Display','off', ...
        'MaxFunctionEvaluations',20000, ...
        'MaxIterations',3000);

    % Multiple initializations.
    scale = median(d);

    if ~isfinite(scale) || scale <= 0
        scale = 1;
    end

    bestTheta = [];
    bestCost = Inf;

    nStarts = 100;

    for k = 1:nStarts

        theta0 = scale * randn(nVars,1);

        if k == 1
            theta0(:) = 0;
            theta0(1) = d(1);
            theta0(2) = d(2);
        end

        theta0(1) = abs(theta0(1)) + 0.1*scale;

        try
            [theta, resnorm, ~, exitflag] = lsqnonlin( ...
                @(t) distanceResiduals2D(t,d,pairs,N), ...
                theta0,lb,ub,opts);

            if exitflag > 0 && isfinite(resnorm) ...
                    && resnorm < bestCost

                bestCost = resnorm;
                bestTheta = theta;
            end

        catch
            % Ignore failed initializations.
        end
    end

    if isempty(bestTheta)
        error('Optimization failed for all initializations.');
    end

    P = parametersToPoints2D(bestTheta,N);

    % Calculate fitted distances.
    delta = P(pairs(:,1),:) - P(pairs(:,2),:);
    dFit = sqrt(sum(delta.^2,2));

    residuals = dFit - d;
    rmse = sqrt(mean(residuals.^2));

end


function P = parametersToPoints2D(t,N)

    P = zeros(N,2);

    % Fixed reference frame.
    P(2,1) = t(1);

    % Remaining points:
    % [x3 y3 x4 y4 ...].
    if N > 2
        P(3:N,:) = reshape(t(2:end),2,N-2).';
    end

end


function r = distanceResiduals2D(t,d,pairs,N)

    P = parametersToPoints2D(t,N);

    delta = P(pairs(:,1),:) - P(pairs(:,2),:);

    r = sqrt(sum(delta.^2,2)) - d;

end
