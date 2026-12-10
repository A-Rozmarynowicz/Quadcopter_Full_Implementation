
function Visualize_Lighthouses_2D(P, d, N)

figure;
scatter(P(:, 1), P(:, 2), "blue", "o", "filled");
hold on;

xlim([-2, 2]);

for i = 1:N
    text(P(i, 1), P(i, 2), sprintf('%d', i-1), ...
        'VerticalAlignment', 'bottom', ...
        'HorizontalAlignment', 'right', ...
        'FontSize', 12, ...
        'Color', 'black');
end

% Draw distance circles (optional).
% for i = 1:N
%     theta = linspace(0, 2*pi, 100);
%     x = P(i,1) + d(i)*cos(theta);
%     y = P(i,2) + d(i)*sin(theta);
%     plot(x, y, 'Color', 'yellow');
% end

% set(gca, 'YDir', 'reverse');

title('2D visualization');
xlabel('x');
ylabel('y');

axis equal;
grid on;

end
